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

#include <stdbool.h>
#include "../include/json_status_codes.h"
#include "decoder.h"

/**
 * Tell whether a value that begins with this character is a number.
 *
 * @param char character
 *   The character.
 *
 * @return bool
 *   True for a minus sign and a digit.
 */
bool json_internal_is_number_start(char character);

/**
 * Read the number at the position of the decoder, and move behind it.
 *
 * libstr takes the point as the decimal sign in every language. A number that is too small
 * becomes the nearest double, or 0.
 *
 * @param struct json_decoder *decoder
 *   The decoder, on a minus sign or a digit.
 * @param double *number_out
 *   Receives the number, only when the answer is JSON_OK.
 *
 * @return enum json_status
 *   JSON_OK for a number. With the reason in the decoder, JSON_WRONG_FORM for something that is no
 *   JSON number, and JSON_TOO_LARGE for one that is too large for a double. JSON_NO_MEMORY can
 *   only come for a number with more characters than any program writes.
 */
enum json_status json_internal_decode_number(struct json_decoder *decoder, double *number_out);

#endif // DECODE_NUMBER_H
