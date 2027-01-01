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
 * @file decode_string.h
 * @brief Read a string of a JSON text.
 */

#ifndef DECODE_STRING_H
#define DECODE_STRING_H

#include "../include/json_status_codes.h"
#include "decoder.h"

/**
 * Read the string at the position of the decoder, and move behind it.
 *
 * The result holds the real characters: each escape becomes its character, and
 * \uXXXX becomes UTF-8.
 *
 * @param struct json_decoder *decoder
 *   The decoder, on the opening quote. When the string is refused, it gets the reason and
 *   its place.
 * @param char **text_out
 *   Receives the characters, which the caller frees with allocator_free(), and NULL when the
 *   answer isn't JSON_OK.
 *
 * @return enum json_status
 *   JSON_OK for a string. JSON_WRONG_FORM when it never closes, or it has a wrong escape or a
 *   control character that isn't escaped. JSON_NO_MEMORY, which leaves no reason in the decoder.
 */
enum json_status json_internal_decode_string(struct json_decoder *decoder, char **text_out);

#endif // DECODE_STRING_H
