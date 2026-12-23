#include <limits.h>
#include <stdint.h>
#include <string.h>
#include <allocator.h>
#include "escape.h"

/**
 * What this file assumes about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(CHAR_BIT == 8, "libjson needs bytes of 8 bits: it writes its texts in UTF-8, and a control character with two digits");

/**
 * The letters that follow the backslash in a short escape, and the characters
 * that they stand for, in the same order (RFC 8259, section 7).
 */
static const char escape_letters[] = "\"\\bfnrt/";
static const char escaped_characters[] = "\"\\\b\f\n\r\t/";

/**
 * The number of hexadecimal digits after \u.
 */
#define UNIT_DIGIT_COUNT 4

/**
 * The ranges of the two halves of a surrogate pair, which a character above U+FFFF
 * needs (RFC 8259, section 7). The first half begins at
 * FIRST_HALF_START, and the second one ends before SECOND_HALF_END.
 */
#define FIRST_HALF_START 0xD800
#define SECOND_HALF_START 0xDC00
#define SECOND_HALF_END 0xE000

/**
 * The number of bits that each half of a pair holds, and the first character
 * that needs a pair.
 */
#define HALF_BITS 10
#define FIRST_PAIRED_CHARACTER 0x10000

/**
 * The size of the part of a string that is written at once.
 */
#define PART_SIZE 256

/**
 * The room that a part keeps free: the longest escape, \u00XX, the closing quote
 * and the closing NUL.
 */
#define PART_RESERVE 8

/**
 * Why half of a surrogate pair is refused, whichever half it is.
 */
static const char missing_half[] = "the other half of a surrogate pair is missing";

/**
 * The places of a string that is being read: in the JSON text, and in its real
 * characters.
 */
struct string_reader {

  /**
   * The next character of the text between the two quotes.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The place for the next byte of the real characters.
   *
   * @var char *output.
   */
  char *output;

  /**
   * Why an escape is refused, or NULL.
   *
   * @var const char *reason.
   */
  const char *reason;
};

/**
 * Refuses the escape that is being read.
 *
 * @param struct string_reader *reader
 *   The reader, which gets the reason.
 * @param const char *reason
 *   Why the escape is refused.
 *
 * @return int
 *   1, for the caller to return.
 */
static int refuse_escape(struct string_reader *reader, const char *reason) {
  reader->reason = reason;
  return 1;
}

/**
 * Translates one side of a short escape into the other.
 *
 * @param const char character
 *   The character to translate.
 * @param const char *from
 *   The list that has the character.
 * @param const char *to
 *   The list with the translations, in the same order.
 *
 * @return char
 *   The translation, or the NUL character when the list doesn't have the
 *   character.
 */
static char translate_escape(const char character, const char *from, const char *to) {
  for (size_t i = 0; from[i] != '\0'; ++i) {
    if (from[i] == character) {
      return to[i];
    }
  }
  return '\0';
}

/**
 * Reads the four hexadecimal digits after \u.
 *
 * @param struct string_reader *reader
 *   The reader, on the first digit. It moves past the last one.
 * @param uint32_t *unit_out
 *   Receives the number, on success only.
 *
 * @return int
 *   0 on success, or 1 with the reason when one of the four characters is no such
 *   digit.
 */
static int read_unit(struct string_reader *reader, uint32_t *unit_out) {
  uint32_t unit = 0;
  for (size_t i = 0; i < UNIT_DIGIT_COUNT; ++i) {
    // The closing quote is no digit, so the loop can't leave the string.
    const int value = st_hexadecimal_value(*reader->text);
    if (value < 0) {
      return refuse_escape(reader, "four hexadecimal digits must follow \\u");
    }
    unit = unit * 16 + (uint32_t)value;
    reader->text++;
  }
  *unit_out = unit;
  return 0;
}

/**
 * Reads the second half of a surrogate pair, and joins the two.
 *
 * @param struct string_reader *reader
 *   The reader, on the character after the first half.
 * @param const uint32_t first_half
 *   The first half.
 * @param uint32_t *character_out
 *   Receives the character, on success only.
 *
 * @return int
 *   0 on success, or 1 with the reason when no second half follows.
 */
static int read_second_half(struct string_reader *reader, const uint32_t first_half, uint32_t *character_out) {
  if (reader->text[0] != '\\' || reader->text[1] != 'u') {
    return refuse_escape(reader, missing_half);
  }
  reader->text += strlen("\\u");
  uint32_t second_half = 0;
  if (read_unit(reader, &second_half) != 0) {
    return 1;
  }
  if (second_half < SECOND_HALF_START || second_half >= SECOND_HALF_END) {
    return refuse_escape(reader, missing_half);
  }
  // The first half holds the higher bits.
  const uint32_t high_bits = (first_half - FIRST_HALF_START) << HALF_BITS;
  *character_out = FIRST_PAIRED_CHARACTER + high_bits + (second_half - SECOND_HALF_START);
  return 0;
}

/**
 * Reads what follows \u: one character, or a surrogate pair.
 *
 * @param struct string_reader *reader
 *   The reader, on the first digit.
 *
 * @return int
 *   0 on success, or 1 with the reason when the escape is refused.
 */
static int read_unicode_escape(struct string_reader *reader) {
  uint32_t character = 0;
  if (read_unit(reader, &character) != 0) {
    return 1;
  }
  // The NUL character would end the C text too early. RFC 8259 lets a parser limit
  // the characters of a string (section 9).
  if (character == 0) {
    return refuse_escape(reader, "a C text can't hold \\u0000");
  }
  // A first half needs its second one.
  if (character >= FIRST_HALF_START && character < SECOND_HALF_START) {
    if (read_second_half(reader, character, &character) != 0) {
      return 1;
    }
  }
  // libstr writes UTF-8 (RFC 3629, section 3), and no half of a pair. So a second
  // half that comes first is refused.
  const size_t byte_count = st_write_utf8(character, reader->output);
  if (byte_count == 0) {
    return refuse_escape(reader, missing_half);
  }
  reader->output += byte_count;
  return 0;
}

/**
 * Reads one escape.
 *
 * @param struct string_reader *reader
 *   The reader, on the backslash. Both of its places move past the escape.
 *
 * @return int
 *   0 on success, or 1 with the reason when the escape is refused.
 */
static int read_escape(struct string_reader *reader) {
  // The character after the backslash says which escape it is.
  const char letter = reader->text[1];
  reader->text += 2;
  if (letter == 'u') {
    return read_unicode_escape(reader);
  }
  const char character = translate_escape(letter, escape_letters, escaped_characters);
  if (character == '\0') {
    return refuse_escape(reader, "JSON has no such escape");
  }
  *reader->output = character;
  reader->output++;
  return 0;
}

/**
 * Copies the characters up to the next escape, or to the end of the string.
 *
 * @param struct string_reader *reader
 *   The reader. Both of its places move past the characters.
 * @param const char *end
 *   The closing quote of the string.
 */
static void copy_plain_characters(struct string_reader *reader, const char *end) {
  const size_t remaining = (size_t)(end - reader->text);
  const char *escape = memchr(reader->text, '\\', remaining);
  const size_t count = (escape != NULL) ? (size_t)(escape - reader->text) : remaining;
  memcpy(reader->output, reader->text, count);
  reader->text += count;
  reader->output += count;
}

/**
 * Counts the characters up to the quote that closes the string.
 *
 * @param const char *text
 *   The text after the opening quote.
 * @param size_t *length_out
 *   Receives the number of characters before the closing quote. On a failure, the
 *   number before the character that can't stand there.
 *
 * @return int
 *   0 on success, or 1 when the string never closes, or has a control character
 *   that isn't escaped.
 */
static int measure_string(const char *text, size_t *length_out) {
  int status = 0;
  size_t length = 0;
  while (text[length] != '"') {
    // The character after a backslash belongs to the escape, so a quote there
    // doesn't close the string.
    if (text[length] == '\\') {
      length++;
    }
    // The closing NUL of the text is below the space too.
    if ((unsigned char)text[length] < ' ') {
      status = 1;
      break;
    }
    length++;
  }
  *length_out = length;
  return status;
}

/** {@inheritdoc} */
char *json_read_string(struct string_tokenizer *tokenizer, const char **reason_out) {
  const char *text = &tokenizer->string[tokenizer->position + 1];
  size_t length = 0;
  if (measure_string(text, &length) != 0) {
    // A string that never closes is shown by its beginning.
    if (text[length] == '\0') {
      *reason_out = "this string never closes";
      return NULL;
    }
    *reason_out = "a control character in a string needs an escape";
    tokenizer->position += 1 + length;
    return NULL;
  }
  // No escape is shorter than the bytes that it stands for, so the length of the
  // text is room enough.
  char *string = allocator_allocate(length + sizeof(""), sizeof(*string));
  if (string == NULL) {
    return NULL;
  }
  const char *end = text + length;
  struct string_reader reader = {.text = text, .output = string, .reason = NULL};
  copy_plain_characters(&reader, end);
  // Before the end, the reader stops on escapes only.
  while (reader.text < end) {
    const char *escape = reader.text;
    if (read_escape(&reader) != 0) {
      *reason_out = reader.reason;
      tokenizer->position += 1 + (size_t)(escape - text);
      allocator_free(string);
      return NULL;
    }
    copy_plain_characters(&reader, end);
  }
  *reader.output = '\0';
  // Put the position on the closing quote.
  tokenizer->position += 1 + length;
  return string;
}

/**
 * Writes one character of a string, as an escape when it needs one.
 *
 * @param char *output
 *   The place for the characters, with room for the longest escape.
 * @param const char character
 *   The character to write.
 *
 * @return size_t
 *   The number of characters written.
 */
static size_t write_character(char *output, const char character) {
  const char hexadecimal_digits[] = "0123456789abcdef";
  const unsigned char value = (unsigned char)character;
  // Most characters need no escape.
  if (value >= ' ' && character != '"' && character != '\\') {
    output[0] = character;
    return 1;
  }
  output[0] = '\\';
  // Use the short escape when there is one.
  const char letter = translate_escape(character, escaped_characters, escape_letters);
  if (letter != '\0') {
    output[1] = letter;
    return 2;
  }
  // Any other control character is below 32, so its first two digits are 0.
  output[1] = 'u';
  output[2] = '0';
  output[3] = '0';
  output[4] = hexadecimal_digits[value / 16];
  output[5] = hexadecimal_digits[value % 16];
  return 6;
}

/** {@inheritdoc} */
int json_write_string(struct string_tokenizer *tokenizer, const char *string) {
  // Make room for the whole string at once, so a long one doesn't grow the text
  // part by part.
  const size_t string_length = strlen(string);
  if (st_expand_string(tokenizer, string_length) != 0) {
    return 1;
  }
  char part[PART_SIZE];
  part[0] = '"';
  size_t length = 1;
  for (size_t i = 0; string[i] != '\0'; ++i) {
    // Append the part while one more escape and the end still fit.
    if (length > PART_SIZE - PART_RESERVE) {
      part[length] = '\0';
      if (st_append_string(tokenizer, part) != 0) {
        return 1;
      }
      length = 0;
    }
    length += write_character(&part[length], string[i]);
  }
  part[length] = '"';
  part[length + 1] = '\0';
  return st_append_string(tokenizer, part);
}
