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
 * @file read_node.c
 * @brief Give what one node has: its type, its name, its neighbors and its value.
 */

#include <float.h>
#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "node.h"
#include "number_block.h"
#include "number_limits.h"

/**
 * What this file assumes about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(INT_MAX == 2147483647, "libjson needs an int of 32 bits: a double must hold its limits exactly");
_Static_assert(DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024, "libjson needs the usual double of 64 bits (IEEE 754): it is what the numbers of a text become");

/** {@inheritdoc} */
enum json_type json_type(const struct json *node) {
  return (node != NULL) ? node->type : JSON_NONE;
}

/** {@inheritdoc} */
const char* json_name(const struct json *node) {
  return (node != NULL) ? node->name : NULL;
}

/** {@inheritdoc} */
const struct json* json_first_child(const struct json *container) {
  return (container != NULL) ? container->first_child : NULL;
}

/** {@inheritdoc} */
const struct json* json_next(const struct json *node) {
  return (node != NULL) ? node->next : NULL;
}

/** {@inheritdoc} */
size_t json_count(const struct json *container) {
  if (json_type(container) == JSON_NUMBERS) {
    return json_internal_count_numbers(container);
  }

  size_t count = 0;
  for (const struct json *child = json_first_child(container); child != NULL; child = child->next) {
    count++;
  }
  return count;
}

/** {@inheritdoc} */
const char* json_node_to_text(const struct json *node) {
  return (node != NULL) ? node->text : NULL;
}

/**
 * Tell whether a node has the value that a call reads.
 *
 * @param const struct json *node
 *   The node, or NULL.
 * @param enum json_type type
 *   The type that the call reads.
 *
 * @return enum json_status
 *   JSON_OK when it has, JSON_BAD_ARGUMENT without a node, and JSON_WRONG_TYPE for another one.
 */
static enum json_status look_at_type(const struct json *node, enum json_type type) {
  if (node == NULL) {
    return JSON_BAD_ARGUMENT;
  }
  return (node->type == type) ? JSON_OK : JSON_WRONG_TYPE;
}

/** {@inheritdoc} */
enum json_status json_node_to_double(const struct json *node, double *value_out) {
  if (value_out == NULL) {
    return JSON_BAD_ARGUMENT;
  }

  enum json_status status = look_at_type(node, JSON_NUMBER);
  *value_out = (status == JSON_OK) ? node->number : (double)NAN;
  return status;
}

/**
 * Read the number of a node when it is one that a call takes.
 *
 * @param const struct json *node
 *   The node, or NULL.
 * @param const struct number_limits *limits
 *   What the call asks of the number.
 * @param double *number_out
 *   Receives the number, which the call may use with JSON_OK only: C leaves open what a cast gives
 *   outside of the limits.
 *
 * @return enum json_status
 *   JSON_OK for a number that the call takes. Otherwise why not.
 */
static enum json_status read_number(const struct json *node, const struct number_limits *limits, double *number_out) {
  enum json_status status = json_node_to_double(node, number_out);
  return (status == JSON_OK) ? json_internal_look_at_number(*number_out, limits) : status;
}

/** {@inheritdoc} */
enum json_status json_node_to_int(const struct json *node, int *value_out) {
  if (value_out == NULL) {
    return JSON_BAD_ARGUMENT;
  }

  const struct number_limits limits = {.minimum = INT_MIN, .maximum = INT_MAX, .is_whole = true};
  double number = 0.0;
  enum json_status status = read_number(node, &limits, &number);
  *value_out = (status == JSON_OK) ? (int)number : INT_MIN;
  return status;
}

/** {@inheritdoc} */
enum json_status json_node_to_size(const struct json *node, size_t *value_out) {
  if (value_out == NULL) {
    return JSON_BAD_ARGUMENT;
  }

  const struct number_limits limits = json_internal_size_limits(0, SIZE_MAX);
  double number = 0.0;
  enum json_status status = read_number(node, &limits, &number);
  *value_out = (status == JSON_OK) ? (size_t)number : SIZE_MAX;
  return status;
}

/** {@inheritdoc} */
enum json_status json_node_to_bool(const struct json *node, bool *value_out) {
  if (value_out == NULL) {
    return JSON_BAD_ARGUMENT;
  }

  enum json_status status = look_at_type(node, JSON_BOOLEAN);
  *value_out = (status == JSON_OK && node->number > 0.0);
  return status;
}
