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
 * @file decode_value.h
 * @brief Read the values of a JSON text, and make a tree of them.
 */

#ifndef DECODE_VALUE_H
#define DECODE_VALUE_H

#include "../include/json_status_codes.h"
#include "../include/json_tree.h"
#include "decoder.h"

/**
 * Decode one value with everything in it, and with the white space on both sides of it.
 *
 * @param struct json_decoder *decoder
 *   The decoder, at the start of a text and without a reason. It moves behind the white space
 *   that follows the value. After a refusal it has the reason, and stands at its place.
 * @param struct json **value_out
 *   Receives the tree, and NULL when the answer isn't JSON_OK.
 *
 * @return enum json_status
 *   JSON_OK when the value is a tree now. JSON_WRONG_FORM or JSON_TOO_LARGE when the text is
 *   refused, and JSON_NO_MEMORY, which leaves no reason in the decoder.
 */
enum json_status json_internal_decode_value(struct json_decoder *decoder, struct json **value_out);

#endif // DECODE_VALUE_H
