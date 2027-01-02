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
 * @file encode_string.h
 * @brief Write a string of a JSON text.
 */

#ifndef ENCODE_STRING_H
#define ENCODE_STRING_H

#include <str_buffer.h>

/**
 * Append a text as a JSON string, between two quotes.
 *
 * A quote, a backslash and each control character are written as an escape. All
 * other characters stay as they are.
 *
 * @param struct str_buffer *buffer
 *   The buffer. It remembers when there is not enough memory.
 * @param const char *text
 *   The characters of the string.
 */
void json_internal_encode_string(struct str_buffer *buffer, const char *text);

#endif // ENCODE_STRING_H
