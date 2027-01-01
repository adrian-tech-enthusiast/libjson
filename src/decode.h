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
 * @file decode.h
 * @brief Read a whole JSON text whose length is known.
 */

#ifndef DECODE_H
#define DECODE_H

#include <stddef.h>
#include "../include/json_status_codes.h"
#include "../include/json_tree.h"

/**
 * Read a JSON text into a tree. A zero byte inside of it is a mistake, like every other
 * character that JSON doesn't have there.
 *
 * @param const char *text
 *   The text, with a closing zero byte behind it.
 * @param size_t length
 *   The number of its bytes, without the closing one.
 * @param struct json_error *error
 *   Receives the reason, or JSON_OK. It can be NULL.
 *
 * @return struct json*
 *   The tree, which json_destroy() frees. NULL when the text is refused, or the memory is
 *   missing.
 */
struct json* json_internal_decode_text(const char *text, size_t length, struct json_error *error);

#endif // DECODE_H
