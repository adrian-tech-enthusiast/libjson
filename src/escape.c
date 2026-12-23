#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include "escape.h"

/**
 * The letters that follow the backslash in a short escape, and the characters
 * that they stand for, in the same order. The slash is the last one, because it
 * is read as an escape and never written as one.
 */
static const char escape_letters[] = "\"\\bfnrt/";
static const char escaped_characters[] = "\"\\\b\f\n\r\t/";

/**
 * The number of short escapes that are read, and the number that are written.
 */
#define READ_ESCAPE_COUNT 8
#define WRITTEN_ESCAPE_COUNT 7

/**
 * The number of hexadecimal digits after \u.
 */
#define UNIT_DIGIT_COUNT 4

/**
 * The ranges of the two halves of a surrogate pair. The first half begins at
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
 * The characters from which UTF-8 needs two bytes, and three. From
 * FIRST_PAIRED_CHARACTER on it needs four.
 */
#define FIRST_TWO_BYTE_CHARACTER 0x80
#define FIRST_THREE_BYTE_CHARACTER 0x800

/**
 * The marks of UTF-8 on the first of two, three and four bytes, and on each byte
 * that follows. A byte that follows holds FOLLOWING_BITS bits of the character.
 */
#define TWO_BYTE_MARK 0xC0
#define THREE_BYTE_MARK 0xE0
#define FOUR_BYTE_MARK 0xF0
#define FOLLOWING_MARK 0x80
#define FOLLOWING_BITS 6
#define FOLLOWING_MASK 0x3F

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
};

/**
 * Translates one side of a short escape into the other.
 *
 * @param const char character
 *   The character to translate.
 * @param const char *from
 *   The list that has the character.
 * @param const char *to
 *   The list with the translations, in the same order.
 * @param const size_t count
 *   The number of characters to look at.
 *
 * @return char
 *   The translation, or the NUL character when the list doesn't have the
 *   character.
 */
static char translate_escape(const char character, const char *from, const char *to, const size_t count) {
  for (size_t i = 0; i < count; ++i) {
    if (from[i] == character) {
      return to[i];
    }
  }
  return '\0';
}

/**
 * Reads the value of one hexadecimal digit.
 *
 * @param const char digit
 *   The digit, in capitals or not.
 *
 * @return int
 *   The value from 0 to 15, or -1 when the character is no such digit.
 */
static int hexadecimal_digit_value(const char digit) {
  if (digit >= '0' && digit <= '9') {
    return digit - '0';
  }
  if (digit >= 'a' && digit <= 'f') {
    return digit - 'a' + 10;
  }
  if (digit >= 'A' && digit <= 'F') {
    return digit - 'A' + 10;
  }
  return -1;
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
 *   0 on success, or 1 when one of the four characters is no such digit.
 */
static int read_unit(struct string_reader *reader, uint32_t *unit_out) {
  uint32_t unit = 0;
  for (size_t i = 0; i < UNIT_DIGIT_COUNT; ++i) {
    // The closing quote is no digit, so the loop can't leave the string.
    const int value = hexadecimal_digit_value(*reader->text);
    if (value < 0) {
      return 1;
    }
    unit = unit * 16 + (uint32_t)value;
    reader->text++;
  }
  *unit_out = unit;
  return 0;
}

/**
 * Appends one character to the output, as UTF-8.
 *
 * @param struct string_reader *reader
 *   The reader. Its output moves past the character.
 * @param const uint32_t character
 *   The number of the character in Unicode, up to 0x10FFFF.
 */
static void append_character(struct string_reader *reader, const uint32_t character) {
  // Below the first limit, the character is its own byte.
  uint32_t mark = 0;
  uint32_t following_bytes = 0;
  if (character >= FIRST_PAIRED_CHARACTER) {
    mark = FOUR_BYTE_MARK;
    following_bytes = 3;
  } else if (character >= FIRST_THREE_BYTE_CHARACTER) {
    mark = THREE_BYTE_MARK;
    following_bytes = 2;
  } else if (character >= FIRST_TWO_BYTE_CHARACTER) {
    mark = TWO_BYTE_MARK;
    following_bytes = 1;
  }
  // The first byte holds the highest bits, after its mark.
  *reader->output = (char)(mark | (character >> (following_bytes * FOLLOWING_BITS)));
  reader->output++;
  // Each byte that follows holds the next bits.
  while (following_bytes > 0) {
    following_bytes--;
    const uint32_t bits = (character >> (following_bytes * FOLLOWING_BITS)) & FOLLOWING_MASK;
    *reader->output = (char)(FOLLOWING_MARK | bits);
    reader->output++;
  }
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
 *   0 on success, or 1 when no second half follows.
 */
static int read_second_half(struct string_reader *reader, const uint32_t first_half, uint32_t *character_out) {
  if (reader->text[0] != '\\' || reader->text[1] != 'u') {
    return 1;
  }
  reader->text += strlen("\\u");
  uint32_t second_half = 0;
  if (read_unit(reader, &second_half) != 0) {
    return 1;
  }
  if (second_half < SECOND_HALF_START || second_half >= SECOND_HALF_END) {
    return 1;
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
 *   0 on success, or 1 when the escape is refused.
 */
static int read_unicode_escape(struct string_reader *reader) {
  uint32_t character = 0;
  if (read_unit(reader, &character) != 0) {
    return 1;
  }
  // The NUL character would end the C text too early.
  if (character == 0) {
    return 1;
  }
  // A second half can't come first.
  if (character >= SECOND_HALF_START && character < SECOND_HALF_END) {
    return 1;
  }
  // A first half needs its second one.
  if (character >= FIRST_HALF_START && character < SECOND_HALF_START) {
    if (read_second_half(reader, character, &character) != 0) {
      return 1;
    }
  }
  append_character(reader, character);
  return 0;
}

/**
 * Reads one escape.
 *
 * @param struct string_reader *reader
 *   The reader, on the backslash. Both of its places move past the escape.
 *
 * @return int
 *   0 on success, or 1 when the escape is refused.
 */
static int read_escape(struct string_reader *reader) {
  // The character after the backslash says which escape it is.
  const char letter = reader->text[1];
  reader->text += 2;
  if (letter == 'u') {
    return read_unicode_escape(reader);
  }
  const char character = translate_escape(letter, escape_letters, escaped_characters, READ_ESCAPE_COUNT);
  if (character == '\0') {
    return 1;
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
 *   Receives the number of characters before the closing quote, on success only.
 *
 * @return int
 *   0 on success, or 1 when the string never closes, or has a control character
 *   that isn't escaped.
 */
static int measure_string(const char *text, size_t *length_out) {
  size_t length = 0;
  while (text[length] != '"') {
    // The character after a backslash belongs to the escape, so a quote there
    // doesn't close the string.
    if (text[length] == '\\') {
      length++;
    }
    // The closing NUL of the text is below the space too.
    if ((unsigned char)text[length] < ' ') {
      return 1;
    }
    length++;
  }
  *length_out = length;
  return 0;
}

/** {@inheritdoc} */
char *json_read_string(struct string_tokenizer *tokenizer) {
  if (st_current_token(tokenizer) != '"') {
    return NULL;
  }
  const char *text = &tokenizer->string[tokenizer->position + 1];
  size_t length = 0;
  if (measure_string(text, &length) != 0) {
    return NULL;
  }
  // No escape is shorter than the bytes that it stands for, so the length of the
  // text is room enough.
  char *string = malloc(length + sizeof(""));
  if (string == NULL) {
    return NULL;
  }
  const char *end = text + length;
  struct string_reader reader = {.text = text, .output = string};
  copy_plain_characters(&reader, end);
  // Before the end, the reader stops on escapes only.
  while (reader.text < end) {
    if (read_escape(&reader) != 0) {
      free(string);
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
  const char letter = translate_escape(character, escaped_characters, escape_letters, WRITTEN_ESCAPE_COUNT);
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
