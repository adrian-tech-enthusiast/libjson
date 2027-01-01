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
 * @file escape.h
 * @brief Which characters of a JSON string need an escape, and the short ones (RFC 8259,
 *   section 7).
 */

#ifndef ESCAPE_H
#define ESCAPE_H

#include <stdbool.h>

/**
 * Tell whether a character is a control character, which can't stand in a string as it is.
 *
 * It is static inline because it is asked for each byte of each string: a string of 100 characters
 * takes 85 ns to read with it, and 225 ns with a call into escape.c.
 *
 * @param char character
 *   The character.
 *
 * @return bool
 *   True below the space, so also for the closing zero byte of a text.
 */
static inline bool json_internal_is_control_character(char character) {
  return (unsigned char)character < ' ';
}

/**
 * Find the character that a short escape stands for.
 *
 * @param char letter
 *   What follows the backslash, such as 'n'.
 *
 * @return char
 *   The character, such as a line feed. The zero byte when JSON has no such escape.
 */
char json_internal_find_escaped_character(char letter);

/**
 * Find the short escape of a character.
 *
 * @param char character
 *   The character, such as a line feed.
 *
 * @return char
 *   What follows the backslash, such as 'n'. The zero byte when there is no short escape.
 */
char json_internal_find_escape_letter(char character);

#endif // ESCAPE_H
