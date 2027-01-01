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
 * @file add_member.c
 * @brief Add a member of each type to an object, without a node of the caller.
 */

#include <stdbool.h>
#include <stddef.h>
#include "../include/json_members.h"
#include "node.h"
#include "number_block.h"

/** {@inheritdoc} */
void json_add_double(struct json *object, const char *name, double value) {
  struct json *number = json_number(value);
  json_object_add(object, name, number);
}

/** {@inheritdoc} */
void json_add_int(struct json *object, const char *name, int value) {
  json_add_double(object, name, value);
}

/** {@inheritdoc} */
void json_add_size(struct json *object, const char *name, size_t value) {
  if (value > JSON_LARGEST_WHOLE) {
    json_internal_remember_refusal(object, JSON_TOO_LARGE);
    return;
  }
  json_add_double(object, name, (double)value);
}

/** {@inheritdoc} */
void json_add_text(struct json *object, const char *name, const char *text) {
  // Without this question, the missing text would look like missing memory.
  if (text == NULL) {
    json_internal_remember_refusal(object, JSON_BAD_ARGUMENT);
    return;
  }
  struct json *string = json_string(text);
  json_object_add(object, name, string);
}

/** {@inheritdoc} */
void json_add_bool(struct json *object, const char *name, bool value) {
  struct json *node = json_bool(value);
  json_object_add(object, name, node);
}

/**
 * Add an array or an object, and give it to fill it.
 *
 * @param struct json *object
 *   The object, or NULL.
 * @param const char *name
 *   The name of the member.
 * @param struct json *container
 *   The new array or object, or NULL when the memory for it is missing.
 *
 * @return struct json*
 *   The container when it is the object's now. NULL when it could not be added, and it is freed
 *   then.
 */
static struct json* add_container(struct json *object, const char *name, struct json *container) {
  const struct json *last_before = (object != NULL) ? object->last_child : NULL;
  json_object_add(object, name, container);

  // Nobody may look at a container that is freed, so the object has to say whether it has a new
  // last child.
  struct json *last_child = (object != NULL) ? object->last_child : NULL;
  return (last_child != last_before) ? last_child : NULL;
}

/** {@inheritdoc} */
struct json* json_add_array(struct json *object, const char *name) {
  struct json *array = json_array();
  return add_container(object, name, array);
}

/** {@inheritdoc} */
struct json* json_add_object(struct json *object, const char *name) {
  struct json *new_object = json_object();
  return add_container(object, name, new_object);
}

/** {@inheritdoc} */
void json_add_numbers(struct json *object, const char *name, const double *numbers, size_t count) {
  // Without this question, the missing numbers would look like missing memory.
  if (numbers == NULL && count > 0) {
    json_internal_remember_refusal(object, JSON_BAD_ARGUMENT);
    return;
  }
  struct json *node = json_numbers(numbers, count);
  json_object_add(object, name, node);
}

/**
 * Write counts or sizes as numbers, until one is too large.
 *
 * @param const size_t *sizes
 *   The counts or sizes.
 * @param double *numbers_out
 *   Receives the numbers.
 * @param size_t count
 *   How many there are.
 *
 * @return enum json_status
 *   JSON_OK when all are written. JSON_TOO_LARGE for one above JSON_LARGEST_WHOLE.
 */
static enum json_status convert_sizes(const size_t *sizes, double *numbers_out, size_t count) {
  for (size_t i = 0; i < count; i++) {
    if (sizes[i] > JSON_LARGEST_WHOLE) {
      return JSON_TOO_LARGE;
    }
    numbers_out[i] = (double)sizes[i];
  }
  return JSON_OK;
}

/** {@inheritdoc} */
void json_add_sizes(struct json *object, const char *name, const size_t *sizes, size_t count) {
  // Without this question, the missing sizes would look like missing memory.
  if (sizes == NULL && count > 0) {
    json_internal_remember_refusal(object, JSON_BAD_ARGUMENT);
    return;
  }

  // The memory comes first: a count that no memory can hold is refused before a size is read.
  struct number_block *block = json_internal_create_block(count);
  enum json_status status = (block != NULL) ? convert_sizes(sizes, block->numbers, count) : JSON_OK;
  struct json *node = (struct json *)block;
  if (status != JSON_OK) {
    json_destroy(&node);
    json_internal_remember_refusal(object, status);
    return;
  }
  json_object_add(object, name, node);
}
