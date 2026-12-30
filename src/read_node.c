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
 * @brief Give what one node has: its type, its key, its neighbors and its value.
 */

#include <float.h>
#include <limits.h>
#include <num.h>
#include "node.h"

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
const char* json_key(const struct json *node) {
  return (node != NULL) ? node->key : NULL;
}

/** {@inheritdoc} */
struct json* json_first_child(const struct json *container) {
  return (container != NULL) ? container->first_child : NULL;
}

/** {@inheritdoc} */
struct json* json_next(const struct json *node) {
  return (node != NULL) ? node->next : NULL;
}

/** {@inheritdoc} */
size_t json_count(const struct json *container) {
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

/** {@inheritdoc} */
int json_node_to_double(const struct json *node, double *value_out) {
  if (json_type(node) != JSON_NUMBER || value_out == NULL) {
    return 1;
  }

  *value_out = node->number;
  return 0;
}

/** {@inheritdoc} */
int json_node_to_int(const struct json *node, int *value_out) {
  double number = 0.0;
  if (json_node_to_double(node, &number) != 0 || value_out == NULL) {
    return 1;
  }

  // C leaves open what a cast gives outside of these limits.
  if (!num_is_between(number, INT_MIN, INT_MAX)) {
    return 1;
  }

  int whole_number = (int)number;

  // The cast cuts the decimals off, so a number that had some is another one now.
  if ((double)whole_number != number) {
    return 1;
  }
  *value_out = whole_number;
  return 0;
}

/** {@inheritdoc} */
int json_node_to_bool(const struct json *node, int *value_out) {
  if (json_type(node) != JSON_BOOLEAN || value_out == NULL) {
    return 1;
  }

  *value_out = node->is_true;
  return 0;
}
