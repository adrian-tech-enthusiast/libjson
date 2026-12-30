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
 * @file encode_value.h
 * @brief Write the nodes of a tree as JSON.
 */

#ifndef ENCODE_VALUE_H
#define ENCODE_VALUE_H

#include <strutils.h>
#include "../include/json.h"

/**
 * Append the text of a node, with everything in it.
 *
 * @param struct st_buffer *buffer
 *   The buffer. It remembers when the memory is missing.
 * @param const struct json *node
 *   The node.
 * @param size_t level
 *   The number of arrays and objects around the node: 0 for the text's own one.
 *
 * @return int
 *   0 on success. 1 when something lies deeper than JSON_MAX_DEPTH allows.
 */
int json_internal_encode_value(struct st_buffer *buffer, const struct json *node, size_t level);

#endif // ENCODE_VALUE_H
