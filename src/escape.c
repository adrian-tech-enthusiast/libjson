/**
 * @file escape.c
 * @brief Read and write the strings of a JSON text, with their escapes.
 */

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
 * A string that is being read: its places in the JSON text and in the real characters.
 */
struct string_reader {

  /**
   * The next character of the text between the two quotes. After a refusal, the escape
   * that is refused.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The closing quote.
   *
   * @var const char *end.
   */
  const char *end;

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
 * The characters of a string that is being written, which wait to be appended together.
 */
struct string_part {

  /**
   * The characters.
   *
   * @var char text[PART_SIZE].
   */
  char text[PART_SIZE];

  /**
   * The number of characters.
   *
   * @var size_t length.
   */
  size_t length;
};

/**
 * Refuse the escape that is being read.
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
 * Translate one side of a short escape into the other.
 *
 * @param char character
 *   The character to translate.
 * @param const char *from
 *   The list that has the character.
 * @param const char *to
 *   The list with the translations, in the same order.
 *
 * @return char
 *   The translation, or the NUL character when the list doesn't have the character.
 */
static char translate_escape(char character, const char *from, const char *to) {
  for (size_t i = 0; from[i] != '\0'; i++) {
    if (from[i] == character) {
      return to[i];
    }
  }
  return '\0';
}

/**
 * Read the four hexadecimal digits after \u.
 *
 * @param struct string_reader *reader
 *   The reader, on the first digit. It moves past the last one.
 * @param uint32_t *unit_out
 *   Receives the number, on success only.
 *
 * @return int
 *   0 on success, or 1 with the reason when one of the four characters is no such digit.
 */
static int read_unit(struct string_reader *reader, uint32_t *unit_out) {
  uint32_t unit = 0;
  for (size_t i = 0; i < UNIT_DIGIT_COUNT; i++) {
    // The closing quote is no digit, so the loop can't leave the string.
    int digit = st_hexadecimal_value(*reader->text);
    if (digit < 0) {
      return refuse_escape(reader, "four hexadecimal digits must follow \\u");
    }
    unit = unit * 16 + (uint32_t)digit;
    reader->text++;
  }
  *unit_out = unit;
  return 0;
}

/**
 * Tell whether a number is the first half of a surrogate pair.
 *
 * @param uint32_t unit
 *   The number.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int is_first_half(uint32_t unit) {
  return unit >= FIRST_HALF_START && unit < SECOND_HALF_START;
}

/**
 * Tell whether a number is the second half of a surrogate pair.
 *
 * @param uint32_t unit
 *   The number.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int is_second_half(uint32_t unit) {
  return unit >= SECOND_HALF_START && unit < SECOND_HALF_END;
}

/**
 * Join the two halves of a surrogate pair.
 *
 * @param uint32_t first_half
 *   The first half, which holds the higher bits.
 * @param uint32_t second_half
 *   The second half.
 *
 * @return uint32_t
 *   The character.
 */
static uint32_t join_halves(uint32_t first_half, uint32_t second_half) {
  uint32_t high_bits = (first_half - FIRST_HALF_START) << HALF_BITS;
  uint32_t low_bits = second_half - SECOND_HALF_START;
  return FIRST_PAIRED_CHARACTER + high_bits + low_bits;
}

/**
 * Read the escape with the second half of a surrogate pair.
 *
 * @param struct string_reader *reader
 *   The reader, on the character behind the first half.
 * @param uint32_t *half_out
 *   Receives the second half, on success only.
 *
 * @return int
 *   0 on success, or 1 with the reason when no second half follows.
 */
static int read_second_half(struct string_reader *reader, uint32_t *half_out) {
  if (reader->text[0] != '\\' || reader->text[1] != 'u') {
    return refuse_escape(reader, missing_half);
  }

  reader->text += strlen("\\u");
  if (read_unit(reader, half_out) != 0) {
    return 1;
  }
  if (!is_second_half(*half_out)) {
    return refuse_escape(reader, missing_half);
  }
  return 0;
}

/**
 * Read the character that \u and its digits stand for, with one more escape when it needs
 * a pair.
 *
 * @param struct string_reader *reader
 *   The reader, on the first digit. It moves past the last one.
 * @param uint32_t *character_out
 *   Receives the character, on success only.
 *
 * @return int
 *   0 on success, or 1 with the reason when the escape is refused.
 */
static int read_coded_character(struct string_reader *reader, uint32_t *character_out) {
  uint32_t unit = 0;
  if (read_unit(reader, &unit) != 0) {
    return 1;
  }
  if (!is_first_half(unit)) {
    *character_out = unit;
    return 0;
  }

  uint32_t second_half = 0;
  if (read_second_half(reader, &second_half) != 0) {
    return 1;
  }
  *character_out = join_halves(unit, second_half);
  return 0;
}

/**
 * Read what follows \u, and write its character.
 *
 * @param struct string_reader *reader
 *   The reader, on the first digit.
 *
 * @return int
 *   0 on success, or 1 with the reason when the escape is refused.
 */
static int read_unicode_escape(struct string_reader *reader) {
  uint32_t character = 0;
  if (read_coded_character(reader, &character) != 0) {
    return 1;
  }
  // The NUL character would end the C text too early. RFC 8259 lets a parser limit the
  // characters of a string (section 9).
  if (character == 0) {
    return refuse_escape(reader, "a C text can't hold \\u0000");
  }

  // libstr writes UTF-8 (RFC 3629, section 3), and no half of a pair. So a second half that
  // comes first is refused.
  size_t byte_count = st_write_utf8(character, reader->output);
  if (byte_count == 0) {
    return refuse_escape(reader, missing_half);
  }
  reader->output += byte_count;
  return 0;
}

/**
 * Read one escape, and write its character.
 *
 * @param struct string_reader *reader
 *   The reader, on the backslash. Both of its places move past the escape.
 *
 * @return int
 *   0 on success, or 1 with the reason when the escape is refused.
 */
static int read_escape(struct string_reader *reader) {
  // The character behind the backslash says which escape it is.
  char letter = reader->text[1];
  reader->text += 2;
  if (letter == 'u') {
    return read_unicode_escape(reader);
  }

  char character = translate_escape(letter, escape_letters, escaped_characters);
  if (character == '\0') {
    return refuse_escape(reader, "JSON has no such escape");
  }
  *reader->output = character;
  reader->output++;
  return 0;
}

/**
 * Copy the characters up to the next escape, or to the end of the string.
 *
 * @param struct string_reader *reader
 *   The reader. Both of its places move past the characters.
 */
static void copy_plain_characters(struct string_reader *reader) {
  size_t remaining = (size_t)(reader->end - reader->text);
  const char *escape = memchr(reader->text, '\\', remaining);
  size_t count = (escape != NULL) ? (size_t)(escape - reader->text) : remaining;
  memcpy(reader->output, reader->text, count);
  reader->text += count;
  reader->output += count;
}

/**
 * Read all characters of a string.
 *
 * @param struct string_reader *reader
 *   The reader, at the start of the string. It ends on the closing quote or, after a
 *   refusal, on the escape that is refused.
 *
 * @return int
 *   0 on success, or 1 with the reason when an escape is refused.
 */
static int read_characters(struct string_reader *reader) {
  copy_plain_characters(reader);
  // Before the end, the reader stops on escapes only.
  while (reader->text < reader->end) {
    const char *escape = reader->text;
    if (read_escape(reader) != 0) {
      reader->text = escape;
      return 1;
    }
    copy_plain_characters(reader);
  }
  return 0;
}

/**
 * Make a text of the real characters of a string.
 *
 * @param struct string_reader *reader
 *   The reader, at the start of the string. It moves as read_characters() says.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(). NULL when an escape is refused,
 *   and NULL without a reason when the memory is missing.
 */
static char *read_real_text(struct string_reader *reader) {
  // No escape is shorter than the bytes that it stands for, so the length of the string is
  // room enough.
  size_t length = (size_t)(reader->end - reader->text);
  char *text = allocator_allocate(length + sizeof(""), sizeof(*text));
  if (text == NULL) {
    return NULL;
  }

  reader->output = text;
  if (read_characters(reader) != 0) {
    allocator_free(text);
    return NULL;
  }
  *reader->output = '\0';
  return text;
}

/**
 * Tell whether a character is one of the control characters that need an escape.
 *
 * @param char character
 *   The character.
 *
 * @return int
 *   1 below the space, so also for the closing NUL of a text; otherwise 0.
 */
static int is_control_character(char character) {
  return (unsigned char)character < ' ';
}

/**
 * Find the end of a string.
 *
 * @param const char *text
 *   The text behind the opening quote.
 *
 * @return const char*
 *   The closing quote. Without one, the first character that can't stand in a string: a
 *   control character that isn't escaped, or the closing NUL of the text.
 */
static const char *find_string_end(const char *text) {
  const char *place = text;
  while (*place != '"' && !is_control_character(*place)) {
    // The character behind a backslash belongs to the escape, so a quote there doesn't
    // close the string.
    if (*place == '\\' && !is_control_character(place[1])) {
      place++;
    }
    place++;
  }
  return place;
}

/** {@inheritdoc} */
char *json_read_string(struct string_tokenizer *tokenizer, const char **reason_out) {
  const char *start = &tokenizer->string[tokenizer->position + 1];
  const char *end = find_string_end(start);
  // A string that never closes is shown by its beginning, so the position stays.
  if (*end == '\0') {
    *reason_out = "this string never closes";
    return NULL;
  }
  if (*end != '"') {
    *reason_out = "a control character in a string needs an escape";
    tokenizer->position = (size_t)(end - tokenizer->string);
    return NULL;
  }

  struct string_reader reader = {.text = start, .end = end, .output = NULL, .reason = NULL};
  char *text = read_real_text(&reader);
  *reason_out = reader.reason;
  tokenizer->position = (size_t)(reader.text - tokenizer->string);
  return text;
}

/**
 * Tell whether a character can't stand in a JSON string as it is.
 *
 * @param char character
 *   The character.
 *
 * @return int
 *   1 for a quote, a backslash and a control character; otherwise 0.
 */
static int needs_escape(char character) {
  return is_control_character(character) || character == '"' || character == '\\';
}

/**
 * Write a control character as \u00XX.
 *
 * @param char *output
 *   The place for the escape.
 * @param unsigned char value
 *   The character. It is below 32, so its first two digits are 0.
 *
 * @return size_t
 *   The number of characters written.
 */
static size_t write_coded_character(char *output, unsigned char value) {
  static const char hexadecimal_digits[] = "0123456789abcdef";
  output[0] = '\\';
  output[1] = 'u';
  output[2] = '0';
  output[3] = '0';
  output[4] = hexadecimal_digits[value / 16];
  output[5] = hexadecimal_digits[value % 16];
  return 6;
}

/**
 * Write one character of a string, as an escape when it needs one.
 *
 * @param char *output
 *   The place for the characters, with room for the longest escape.
 * @param char character
 *   The character to write.
 *
 * @return size_t
 *   The number of characters written.
 */
static size_t write_character(char *output, char character) {
  if (!needs_escape(character)) {
    output[0] = character;
    return 1;
  }

  char letter = translate_escape(character, escaped_characters, escape_letters);
  if (letter == '\0') {
    return write_coded_character(output, (unsigned char)character);
  }
  output[0] = '\\';
  output[1] = letter;
  return 2;
}

/**
 * Append a part of a string to the text, and empty the part.
 *
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 * @param struct string_part *part
 *   The part, with room for its closing NUL.
 *
 * @return int
 *   0 on success, or 1 when the memory is missing.
 */
static int append_part(struct string_tokenizer *tokenizer, struct string_part *part) {
  part->text[part->length] = '\0';
  part->length = 0;
  return st_append_string(tokenizer, part->text);
}

/** {@inheritdoc} */
int json_write_string(struct string_tokenizer *tokenizer, const char *string) {
  // Make room for the whole string at once, so a long one doesn't grow the text part by
  // part.
  size_t string_length = strlen(string);
  if (st_expand_string(tokenizer, string_length) != 0) {
    return 1;
  }

  struct string_part part;
  part.text[0] = '"';
  part.length = 1;
  for (size_t i = 0; i < string_length; i++) {
    // Append the part while one more escape and the end still fit.
    if (part.length > PART_SIZE - PART_RESERVE && append_part(tokenizer, &part) != 0) {
      return 1;
    }
    part.length += write_character(&part.text[part.length], string[i]);
  }
  part.text[part.length] = '"';
  part.length++;
  return append_part(tokenizer, &part);
}
