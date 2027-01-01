/*
  +----------------------------------------------------------------------+
  | Copyright 2024-2026 Adrián Morelos                                   |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file decode_string.c
 * @brief Read a string of a JSON text, and make its real characters of the escapes.
 *   encode_string.c writes it.
 *
 * It goes over the string twice. First find_string_end() looks for the closing quote, so the
 * length is known, and a block of this length has room for everything. Then read_characters()
 * copies what stands between the escapes, and writes the character of each escape.
 *
 * The four digits of \uXXXX are one number of 16 bits, which is called a unit here. One unit
 * is a whole character, or half of one: a character above U+FFFF has two units, each with a
 * \u of its own, and they are called a surrogate pair (RFC 8259, section 7).
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <allocator.h>
#include <str_number.h>
#include <utf8.h>
#include "decode_string.h"
#include "escape.h"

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
 * Why half of a surrogate pair is refused, whichever half it is.
 */
static const char missing_half[] = "the other half of a surrogate pair is missing";

/**
 * A string that is being read: its places in the JSON text and in the real characters.
 *
 * json_internal_decode_string() sets the places in the text, and read_real_text() the one for
 * the output. Each function that reads something moves them on.
 */
struct string_reader {

  /**
   * The next character of the text between the two quotes.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The backslash of the escape that is being read, which read_characters() sets. After a
   * refusal, the escape that is wrong.
   *
   * @var const char *escape.
   */
  const char *escape;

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
   * Why an escape is refused, which refuse_escape() sets, or NULL.
   *
   * @var const char *reason.
   */
  const char *reason;
};

/**
 * Refuse the escape that is being read.
 *
 * @param struct string_reader *reader
 *   The reader, which gets the reason.
 * @param const char *reason
 *   Why the escape is refused.
 *
 * @return enum json_status
 *   JSON_WRONG_FORM, for the caller to return.
 */
static enum json_status refuse_escape(struct string_reader *reader, const char *reason) {
  reader->reason = reason;
  return JSON_WRONG_FORM;
}

/**
 * Read a unit: the four hexadecimal digits after \u.
 *
 * @param struct string_reader *reader
 *   The reader, on the first digit. It moves past the last one.
 * @param uint32_t *unit_out
 *   Receives the unit, on success only.
 *
 * @return enum json_status
 *   JSON_OK, or JSON_WRONG_FORM with the reason when one of the four characters is no such digit.
 */
static enum json_status read_unit(struct string_reader *reader, uint32_t *unit_out) {
  // The closing quote is no digit, so libstr doesn't read behind the string.
  size_t unit = 0;
  if (str_parse_hexadecimal_size(reader->text, UNIT_DIGIT_COUNT, &unit) != STR_OK) {
    return refuse_escape(reader, "four hexadecimal digits must follow \\u");
  }
  reader->text += UNIT_DIGIT_COUNT;
  *unit_out = (uint32_t)unit;
  return JSON_OK;
}

/**
 * Tell whether a unit is the first half of a surrogate pair.
 *
 * @param uint32_t unit
 *   The unit.
 *
 * @return bool
 *   True when it is.
 */
static bool is_first_half(uint32_t unit) {
  return unit >= FIRST_HALF_START && unit < SECOND_HALF_START;
}

/**
 * Tell whether a unit is the second half of a surrogate pair.
 *
 * @param uint32_t unit
 *   The unit.
 *
 * @return bool
 *   True when it is.
 */
static bool is_second_half(uint32_t unit) {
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
 *   Receives the second half. After a refusal, what is there has no meaning.
 *
 * @return enum json_status
 *   JSON_OK, or JSON_WRONG_FORM with the reason when no second half follows.
 */
static enum json_status read_second_half(struct string_reader *reader, uint32_t *half_out) {
  if (reader->text[0] != '\\' || reader->text[1] != 'u') {
    return refuse_escape(reader, missing_half);
  }

  const char *second_escape = reader->text;
  reader->text += strlen("\\u");
  if (read_unit(reader, half_out) != JSON_OK) {
    // The first escape is right, so this one is the place of the mistake.
    reader->escape = second_escape;
    return JSON_WRONG_FORM;
  }
  if (!is_second_half(*half_out)) {
    return refuse_escape(reader, missing_half);
  }
  return JSON_OK;
}

/**
 * Read what follows \u, with one more escape when that is half of a pair, and write the
 * character.
 *
 * @param struct string_reader *reader
 *   The reader, on the first digit. It moves past the last one.
 *
 * @return enum json_status
 *   JSON_OK, or JSON_WRONG_FORM with the reason when the escape is refused.
 */
static enum json_status read_unicode_escape(struct string_reader *reader) {
  uint32_t character = 0;
  if (read_unit(reader, &character) != JSON_OK) {
    return JSON_WRONG_FORM;
  }
  if (is_first_half(character)) {
    uint32_t second_half = 0;
    if (read_second_half(reader, &second_half) != JSON_OK) {
      return JSON_WRONG_FORM;
    }
    character = join_halves(character, second_half);
  }

  // A zero byte would end the C text too early. RFC 8259 lets a parser limit the
  // characters of a string (section 9).
  if (character == 0) {
    return refuse_escape(reader, "a C text can't hold \\u0000");
  }

  // libutf8 writes UTF-8 (RFC 3629, section 3), and no half of a pair. So a second half that
  // comes first is refused.
  size_t byte_count = utf8_write_character(character, reader->output);
  if (byte_count == 0) {
    return refuse_escape(reader, missing_half);
  }
  reader->output += byte_count;
  return JSON_OK;
}

/**
 * Read one escape, and write its character.
 *
 * @param struct string_reader *reader
 *   The reader, on the backslash. Both of its places move past the escape.
 *
 * @return enum json_status
 *   JSON_OK, or JSON_WRONG_FORM with the reason when the escape is refused.
 */
static enum json_status read_escape(struct string_reader *reader) {
  // The character behind the backslash says which escape it is.
  char letter = reader->text[1];
  reader->text += 2;
  if (letter == 'u') {
    return read_unicode_escape(reader);
  }

  char character = json_internal_find_escaped_character(letter);
  if (character == '\0') {
    return refuse_escape(reader, "JSON has no such escape");
  }
  *reader->output = character;
  reader->output++;
  return JSON_OK;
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
 *   The reader, at the start of the string. It ends on the closing quote. After a refusal,
 *   its escape is the one that is wrong.
 *
 * @return enum json_status
 *   JSON_OK, or JSON_WRONG_FORM with the reason when an escape is refused.
 */
static enum json_status read_characters(struct string_reader *reader) {
  copy_plain_characters(reader);

  // Before the end, the reader stops on escapes only.
  while (reader->text < reader->end) {
    reader->escape = reader->text;
    if (read_escape(reader) != JSON_OK) {
      return JSON_WRONG_FORM;
    }
    copy_plain_characters(reader);
  }
  return JSON_OK;
}

/**
 * Make a text of the real characters of a string.
 *
 * @param struct string_reader *reader
 *   The reader, at the start of the string. It moves as read_characters() says.
 * @param char **text_out
 *   Receives the text, which the caller frees with allocator_free(), only when the answer is
 *   JSON_OK.
 *
 * @return enum json_status
 *   JSON_OK, JSON_WRONG_FORM with the reason when an escape is refused, or JSON_NO_MEMORY.
 */
static enum json_status read_real_text(struct string_reader *reader, char **text_out) {
  // No escape is shorter than the bytes that it stands for, so the length of the string is
  // room enough.
  size_t length = (size_t)(reader->end - reader->text);
  char *text = allocator_allocate(length + sizeof(""), sizeof(*text));
  if (text == NULL) {
    return JSON_NO_MEMORY;
  }

  reader->output = text;
  if (read_characters(reader) != JSON_OK) {
    allocator_free(text);
    return JSON_WRONG_FORM;
  }
  *reader->output = '\0';
  *text_out = text;
  return JSON_OK;
}

/**
 * Find the end of a string.
 *
 * @param const char *text
 *   The text behind the opening quote.
 *
 * @return const char*
 *   The closing quote. Without one, the first character that can't stand in a string: a
 *   control character that isn't escaped, or the closing zero byte of the text.
 */
static const char* find_string_end(const char *text) {
  const char *place = text;
  while (*place != '"' && !json_internal_is_control_character(*place)) {
    // The character behind a backslash belongs to the escape, so a quote there doesn't
    // close the string.
    if (*place == '\\' && !json_internal_is_control_character(place[1])) {
      place++;
    }
    place++;
  }
  return place;
}

/** {@inheritdoc} */
enum json_status json_internal_decode_string(struct json_decoder *decoder, char **text_out) {
  *text_out = NULL;
  const char *start = decoder->position + 1;
  const char *end = find_string_end(start);

  // A string that never closes is shown by its beginning, so the position stays.
  if (*end == '\0') {
    return json_internal_refuse(decoder, end, "this string never closes");
  }
  if (*end != '"') {
    decoder->position = end;
    return json_internal_refuse(decoder, end, "a control character in a string needs an escape");
  }

  struct string_reader reader = {.text = start, .escape = start, .end = end, .output = NULL, .reason = NULL};
  enum json_status status = read_real_text(&reader, text_out);
  if (status == JSON_WRONG_FORM) {
    decoder->position = reader.escape;
    return json_internal_refuse(decoder, reader.escape, reader.reason);
  }
  if (status == JSON_OK) {
    decoder->position = end + 1;
  }
  return status;
}
