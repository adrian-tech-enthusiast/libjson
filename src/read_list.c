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
 * @file read_list.c
 * @brief Read a member that is a list of numbers into an array of the program.
 *
 * Each list is gone through twice: the first time every element is looked at, and only then the
 * array is written. So a wrong element at the end leaves the array as it was, and no memory is
 * needed for it.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <num_check.h>
#include "../include/json_members.h"
#include "error.h"
#include "member_call.h"
#include "node.h"
#include "number_limits.h"

/**
 * Room for what is wrong with the number of elements: a few words, two numbers, and the closing
 * zero byte.
 */
#define COUNT_REASON_SIZE 64

/**
 * The elements of a list from one place on. A list has either its numbers in one block, or a node
 * for each element.
 */
struct elements {

  /**
   * The next number of the block, or NULL.
   *
   * @var const double *number.
   */
  const double *number;

  /**
   * The next node of a list without a block.
   *
   * @var const struct json *node.
   */
  const struct json *node;
};

/**
 * Begin at the first element of a list.
 *
 * @param const struct json *list
 *   The list.
 *
 * @return struct elements
 *   All of its elements.
 */
static struct elements begin_elements(const struct json *list) {
  return (struct elements){.number = json_node_to_numbers(list), .node = json_first_child(list)};
}

/**
 * Tell whether the next element is a number.
 *
 * @param const struct elements *elements
 *   The elements, at least one.
 *
 * @return bool
 *   True when it is one. In a block, each is.
 */
static bool is_number(const struct elements *elements) {
  return elements->number != NULL || elements->node->type == JSON_NUMBER;
}

/**
 * Take the next element, which is a number.
 *
 * @param struct elements *elements
 *   The elements, which begin one place further afterwards.
 *
 * @return double
 *   The number.
 */
static double take_number(struct elements *elements) {
  if (elements->number != NULL) {
    double number = *elements->number;
    elements->number++;
    return number;
  }
  double number = elements->node->number;
  elements->node = json_next(elements->node);
  return number;
}

/**
 * Find the list that a call reads, when it has the right number of elements.
 *
 * @param const struct member_call *call
 *   The call.
 * @param size_t count
 *   How many elements it needs.
 * @param enum json_status *status_out
 *   Receives JSON_OK, or why there is no such list.
 *
 * @return const struct json*
 *   The list, or NULL.
 */
static const struct json* find_list(const struct member_call *call, size_t count, enum json_status *status_out) {
  const struct json *list = json_internal_find_any_member(call, status_out);
  if (list == NULL) {
    return NULL;
  }
  if (list->type != JSON_ARRAY && list->type != JSON_NUMBERS) {
    *status_out = json_internal_refuse_type(call, JSON_ARRAY);
    return NULL;
  }
  size_t element_count = json_count(list);
  if (element_count != count) {
    char what_is_wrong[COUNT_REASON_SIZE];
    const char *word = (element_count == 1) ? "element" : "elements";
    (void)snprintf(what_is_wrong, sizeof(what_is_wrong), "has %zu %s, not %zu", element_count, word, count); // It fits.
    *status_out = json_internal_refuse_member(call, (element_count < count) ? JSON_TOO_SMALL : JSON_TOO_LARGE, what_is_wrong);
    return NULL;
  }
  return list;
}

/**
 * Look at each element of a list.
 *
 * @param const struct member_call *call
 *   The call.
 * @param const struct json *list
 *   The list.
 * @param const struct number_limits *limits
 *   What the call asks of each number.
 * @param size_t count
 *   The number of elements.
 *
 * @return enum json_status
 *   JSON_OK when each element is a finite number that the call takes. Otherwise what is wrong with
 *   the first one that isn't.
 */
static enum json_status look_at_elements(const struct member_call *call, const struct json *list, const struct number_limits *limits, size_t count) {
  struct member_call element_call = *call;
  struct elements elements = begin_elements(list);
  for (size_t i = 0; i < count; i++) {
    element_call.element = i + 1;
    if (!is_number(&elements)) {
      return json_internal_refuse_type(&element_call, JSON_NUMBER);
    }
    double number = take_number(&elements);
    enum json_status status = json_internal_look_at_number(number, limits);
    if (status == JSON_OK && !num_is_finite(number)) {
      status = JSON_NOT_FINITE;
    }
    if (status != JSON_OK) {
      return json_internal_refuse_number(&element_call, status, limits);
    }
  }
  json_internal_clear_error(call->error);
  return JSON_OK;
}

/**
 * Find the list that a call reads, when everything about it is right.
 *
 * @param const struct member_call *call
 *   The call.
 * @param const struct number_limits *limits
 *   What the call asks of each number.
 * @param size_t count
 *   How many numbers the list needs.
 * @param enum json_status *status_out
 *   Receives JSON_OK, or what is wrong.
 *
 * @return const struct json*
 *   The list, or NULL.
 */
static const struct json* find_right_list(const struct member_call *call, const struct number_limits *limits, size_t count, enum json_status *status_out) {
  const struct json *list = find_list(call, count, status_out);
  if (list == NULL) {
    return NULL;
  }
  *status_out = look_at_elements(call, list, limits, count);
  return (*status_out == JSON_OK) ? list : NULL;
}

/** {@inheritdoc} */
enum json_status json_read_numbers(const struct json *object, const char *name, double *values_out, size_t count, struct json_error *error) {
  const struct member_call call = {.object = object, .name = name, .error = error};
  if (values_out == NULL && count > 0) {
    return json_internal_refuse_without_place(&call);
  }

  const struct number_limits limits = {.minimum = -INFINITY, .maximum = INFINITY, .is_whole = false};
  enum json_status status = JSON_OK;
  const struct json *list = find_right_list(&call, &limits, count, &status);
  if (list == NULL) {
    return status;
  }
  struct elements elements = begin_elements(list);
  for (size_t i = 0; i < count; i++) {
    values_out[i] = take_number(&elements);
  }
  return JSON_OK;
}

/** {@inheritdoc} */
enum json_status json_read_sizes(const struct json *object, const char *name, size_t *values_out, size_t count, struct json_error *error) {
  const struct member_call call = {.object = object, .name = name, .error = error};
  if (values_out == NULL && count > 0) {
    return json_internal_refuse_without_place(&call);
  }

  const struct number_limits limits = {.minimum = 0.0, .maximum = (double)JSON_LARGEST_WHOLE, .is_whole = true};
  enum json_status status = JSON_OK;
  const struct json *list = find_right_list(&call, &limits, count, &status);
  if (list == NULL) {
    return status;
  }
  struct elements elements = begin_elements(list);
  for (size_t i = 0; i < count; i++) {
    double number = take_number(&elements);
    values_out[i] = (size_t)number;
  }
  return JSON_OK;
}
