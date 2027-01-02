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

#include <stddef.h>
#include <str_buffer.h>
#include "../include/json_status_codes.h"
#include "../include/json_tree.h"

/**
 * Append the text of a node, with everything in it.
 *
 * @param struct str_buffer *buffer
 *   The buffer. It remembers when there is not enough memory.
 * @param const struct json *node
 *   The node.
 * @param size_t level
 *   The number of arrays and objects around the node: 0 for the text's own one.
 * @param const struct json **wrong_node_out
 *   Receives the node that can't be written, only when the answer isn't JSON_OK.
 *
 * @return enum json_status
 *   JSON_OK when the node is written. JSON_NOT_FINITE for a number, JSON_TOO_LARGE for an array or
 *   an object that lies deeper than JSON_MAX_DEPTH allows, and for one that could not take a child
 *   what it remembers.
 */
enum json_status json_internal_encode_value(struct str_buffer *buffer, const struct json *node, size_t level, const struct json **wrong_node_out);

#endif // ENCODE_VALUE_H
