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
 * @file encode_value.c
 * @brief Write the value of each type of node as JSON. A string has a file of its own.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <str_number.h>
#include "../include/json_text.h"
#include "encode_string.h"
#include "encode_value.h"
#include "node.h"

/**
 * Append the children of an array or an object, with the commas between them.
 *
 * @param struct str_buffer *buffer
 *   The buffer.
 * @param const struct json *container
 *   The array or the object.
 * @param size_t level
 *   The number of arrays and objects around the children, with this one.
 * @param const struct json **wrong_node_out
 *   Receives the node that can't be written, only when the answer isn't JSON_OK.
 *
 * @return enum json_status
 *   JSON_OK when all of them are written.
 */
static enum json_status encode_children(struct str_buffer *buffer, const struct json *container, size_t level, const struct json **wrong_node_out) {
  for (const struct json *child = container->first_child; child != NULL; child = child->next) {
    if (child->previous != NULL) {
      str_buffer_append(buffer, ",");
    }
    if (child->name != NULL) {
      json_internal_encode_string(buffer, child->name);
      str_buffer_append(buffer, ":");
    }
    enum json_status status = json_internal_encode_value(buffer, child, level, wrong_node_out);
    if (status != JSON_OK) {
      return status;
    }
  }
  return JSON_OK;
}

/**
 * Append an array or an object.
 *
 * @param struct str_buffer *buffer
 *   The buffer.
 * @param const struct json *container
 *   The array or the object.
 * @param size_t level
 *   The number of arrays and objects around this one.
 * @param const struct json **wrong_node_out
 *   Receives the node that can't be written, only when the answer isn't JSON_OK.
 *
 * @return enum json_status
 *   JSON_OK when it is written. Otherwise why not.
 */
static enum json_status encode_container(struct str_buffer *buffer, const struct json *container, size_t level, const struct json **wrong_node_out) {
  // One level more than the limit is refused: json_decode() couldn't read the text again,
  // and the calls inside each other could use up the stack.
  enum json_status status = (level >= JSON_MAX_DEPTH) ? JSON_TOO_LARGE : container->refusal;
  if (status != JSON_OK) {
    *wrong_node_out = container;
    return status;
  }

  bool is_array = (container->type == JSON_ARRAY);
  str_buffer_append(buffer, is_array ? "[" : "{");
  status = encode_children(buffer, container, level + 1, wrong_node_out);
  str_buffer_append(buffer, is_array ? "]" : "}");
  return status;
}

/**
 * Append a number.
 *
 * @param struct str_buffer *buffer
 *   The buffer.
 * @param const struct json *node
 *   The node that has the number.
 * @param double number
 *   The number.
 * @param const struct json **wrong_node_out
 *   Receives the node when the number isn't finite.
 *
 * @return enum json_status
 *   JSON_OK, or JSON_NOT_FINITE for a number that JSON doesn't have.
 */
static enum json_status encode_number(struct str_buffer *buffer, const struct json *node, double number, const struct json **wrong_node_out) {
  if (!isfinite(number)) {
    *wrong_node_out = node;
    return JSON_NOT_FINITE;
  }

  char text[STR_DOUBLE_TEXT_SIZE];
  str_write_short_double(number, text);
  str_buffer_append(buffer, text);
  return JSON_OK;
}

/**
 * Append the numbers of one node as an array.
 *
 * @param struct str_buffer *buffer
 *   The buffer.
 * @param const struct json *node
 *   The node, whose type is JSON_NUMBERS.
 * @param size_t level
 *   The number of arrays and objects around it.
 * @param const struct json **wrong_node_out
 *   Receives the node when it can't be written.
 *
 * @return enum json_status
 *   JSON_OK when all of them are written. Otherwise why not.
 */
static enum json_status encode_numbers(struct str_buffer *buffer, const struct json *node, size_t level, const struct json **wrong_node_out) {
  // In the text it is an array as every other one, so it counts as a level.
  if (level >= JSON_MAX_DEPTH) {
    *wrong_node_out = node;
    return JSON_TOO_LARGE;
  }

  const double *numbers = json_node_to_numbers(node);
  size_t count = json_count(node);
  str_buffer_append(buffer, "[");
  for (size_t i = 0; i < count; i++) {
    if (i > 0) {
      str_buffer_append(buffer, ",");
    }
    enum json_status status = encode_number(buffer, node, numbers[i], wrong_node_out);
    if (status != JSON_OK) {
      return status;
    }
  }
  str_buffer_append(buffer, "]");
  return JSON_OK;
}

/** {@inheritdoc} */
enum json_status json_internal_encode_value(struct str_buffer *buffer, const struct json *node, size_t level, const struct json **wrong_node_out) {
  if (node->type == JSON_ARRAY || node->type == JSON_OBJECT) {
    return encode_container(buffer, node, level, wrong_node_out);
  }
  if (node->type == JSON_NUMBER) {
    return encode_number(buffer, node, node->number, wrong_node_out);
  }
  if (node->type == JSON_NUMBERS) {
    return encode_numbers(buffer, node, level, wrong_node_out);
  }

  if (node->type == JSON_STRING) {
    json_internal_encode_string(buffer, node->text);
  } else if (node->type == JSON_BOOLEAN) {
    str_buffer_append(buffer, (node->number > 0.0) ? "true" : "false");
  } else {
    // JSON_NULL is the only type that is left.
    str_buffer_append(buffer, "null");
  }
  return JSON_OK;
}
