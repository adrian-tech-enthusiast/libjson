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

#include "encode_string.h"
#include "encode_value.h"
#include "node.h"

/**
 * Append a part of the text that needs no escapes.
 *
 * @param struct st_buffer *buffer
 *   The buffer.
 * @param const char *part
 *   The part.
 */
static void append(struct st_buffer *buffer, const char *part) {
  (void)st_buffer_append(buffer, part); // The buffer remembers when it refuses a piece.
}

/**
 * Append the children of an array or an object, with the commas between them.
 *
 * @param struct st_buffer *buffer
 *   The buffer.
 * @param const struct json *container
 *   The array or the object.
 * @param size_t level
 *   The number of arrays and objects around the children, with this one.
 *
 * @return int
 *   0 on success. 1 when something lies too deep.
 */
static int encode_children(struct st_buffer *buffer, const struct json *container, size_t level) {
  for (const struct json *child = container->first_child; child != NULL; child = child->next) {
    if (child->previous != NULL) {
      append(buffer, ",");
    }
    if (child->key != NULL) {
      json_internal_encode_string(buffer, child->key);
      append(buffer, ":");
    }
    if (json_internal_encode_value(buffer, child, level) != 0) {
      return 1;
    }
  }
  return 0;
}

/**
 * Append an array or an object.
 *
 * @param struct st_buffer *buffer
 *   The buffer.
 * @param const struct json *container
 *   The array or the object.
 * @param size_t level
 *   The number of arrays and objects around this one.
 *
 * @return int
 *   0 on success. 1 when something lies too deep.
 */
static int encode_container(struct st_buffer *buffer, const struct json *container, size_t level) {
  // One level more than the limit is refused: json_decode() couldn't read the text again,
  // and the calls inside each other could use up the stack.
  if (level >= JSON_MAX_DEPTH) {
    return 1;
  }

  int is_array = (container->type == JSON_ARRAY);
  append(buffer, (is_array != 0) ? "[" : "{");
  if (encode_children(buffer, container, level + 1) != 0) {
    return 1;
  }
  append(buffer, (is_array != 0) ? "]" : "}");
  return 0;
}

/** {@inheritdoc} */
int json_internal_encode_value(struct st_buffer *buffer, const struct json *node, size_t level) {
  if (node->type == JSON_ARRAY || node->type == JSON_OBJECT) {
    return encode_container(buffer, node, level);
  }

  if (node->type == JSON_STRING) {
    json_internal_encode_string(buffer, node->text);
  } else if (node->type == JSON_NUMBER) {
    (void)st_buffer_append_double(buffer, node->number); // As in append().
  } else if (node->type == JSON_BOOLEAN) {
    append(buffer, (node->is_true != 0) ? "true" : "false");
  } else {
    // JSON_NULL is the only type that is left.
    append(buffer, "null");
  }
  return 0;
}
