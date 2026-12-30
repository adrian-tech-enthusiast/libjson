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
 * @file decode_number.h
 * @brief Read a number of a JSON text.
 */

#ifndef DECODE_NUMBER_H
#define DECODE_NUMBER_H

#include "decoder.h"

/**
 * Tell whether a value that begins with this character is a number.
 *
 * @param char character
 *   The character.
 *
 * @return int
 *   1 for a minus sign and a digit; otherwise 0.
 */
int json_internal_is_number_start(char character);

/**
 * Read the number at the position of the decoder, and move behind it.
 *
 * libstr takes the point as the decimal sign in every language. A number that is too small
 * becomes the nearest double, or 0.
 *
 * @param struct json_decoder *decoder
 *   The decoder, on a minus sign or a digit.
 *
 * @return struct json*
 *   The node of the number. NULL with the reason in the decoder when it is no JSON number, or
 *   too large for a double. NULL without a reason when the memory is missing.
 */
struct json* json_internal_decode_number(struct json_decoder *decoder);

#endif // DECODE_NUMBER_H
