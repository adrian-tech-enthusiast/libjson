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
 * @file encode_string.c
 * @brief Write a string of a JSON text, with its escapes. decode_string.c reads it.
 */

#include <limits.h>
#include "encode_string.h"
#include "escape.h"

/**
 * What this file assumes about the machine: a byte has two hexadecimal digits, as \u00XX
 * writes them. A compiler that has it otherwise stops here with the message.
 */
_Static_assert(CHAR_BIT == 8, "libjson needs bytes of 8 bits: it writes its texts in UTF-8, and a control character with two digits");

/**
 * The size of the part of a string that is written at once.
 */
#define PART_SIZE 256

/**
 * The room that a part keeps free: the longest escape, \u00XX, the closing quote
 * and the closing zero byte.
 */
#define PART_RESERVE 8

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
 * Tell whether a character can't stand in a JSON string as it is.
 *
 * @param char character
 *   The character.
 *
 * @return int
 *   1 for a quote, a backslash and a control character; otherwise 0.
 */
static int needs_escape(char character) {
  return json_internal_is_control_character(character) || character == '"' || character == '\\';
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
static size_t write_unicode_escape(char *output, unsigned char value) {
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

  char letter = json_internal_find_escape_letter(character);
  if (letter == '\0') {
    return write_unicode_escape(output, (unsigned char)character);
  }
  output[0] = '\\';
  output[1] = letter;
  return 2;
}

/**
 * Append a part of a string to the buffer, and empty the part.
 *
 * @param struct st_buffer *buffer
 *   The buffer.
 * @param struct string_part *part
 *   The part, with room for its closing zero byte.
 */
static void append_part(struct st_buffer *buffer, struct string_part *part) {
  part->text[part->length] = '\0';
  part->length = 0;
  (void)st_buffer_append(buffer, part->text); // The buffer remembers when it refuses a piece.
}

/** {@inheritdoc} */
void json_internal_encode_string(struct st_buffer *buffer, const char *text) {
  struct string_part part;
  part.text[0] = '"';
  part.length = 1;
  for (size_t i = 0; text[i] != '\0'; i++) {
    // Append the part while one more escape and the end still fit.
    if (part.length > PART_SIZE - PART_RESERVE) {
      append_part(buffer, &part);
    }
    part.length += write_character(&part.text[part.length], text[i]);
  }
  part.text[part.length] = '"';
  part.length++;
  append_part(buffer, &part);
}
