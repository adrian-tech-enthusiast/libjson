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
 * @file escape.c
 * @brief The short escapes of a JSON string, such as \n, for the files that read and write one.
 */

#include <stddef.h>
#include "escape.h"

/**
 * The letters that follow the backslash in a short escape, and the characters
 * that they stand for, in the same order (RFC 8259, section 7).
 */
static const char escape_letters[] = "\"\\bfnrt/";
static const char escaped_characters[] = "\"\\\b\f\n\r\t/";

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
 *   The translation, or the zero byte when the list doesn't have the character.
 */
static char translate_escape(char character, const char *from, const char *to) {
  for (size_t i = 0; from[i] != '\0'; i++) {
    if (from[i] == character) {
      return to[i];
    }
  }
  return '\0';
}

/** {@inheritdoc} */
char json_internal_find_escaped_character(char letter) {
  return translate_escape(letter, escape_letters, escaped_characters);
}

/** {@inheritdoc} */
char json_internal_find_escape_letter(char character) {
  return translate_escape(character, escaped_characters, escape_letters);
}
