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
 * @file json_create_unit_tests.c
 * @brief The tests of the functions that create a node.
 */

#include <float.h>
#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <test.h>
#include "json_create_unit_tests.h"
#include "tree_checks.h"

/**
 * Check a new node: its type and its text, and that it stands alone. Then free it.
 *
 * @param const char *name
 *   The call that made it, for the report.
 * @param struct json *node
 *   The node.
 * @param enum json_type type
 *   The type that it must have.
 * @param const char *text
 *   Its JSON text.
 *
 * @return int
 *   The number of failures.
 */
static int check_new_node(const char *name, struct json *node, enum json_type type, const char *text) {
  int failure_count = check_tree_text(name, node, text);
  enum json_type actual_type = json_type(node);
  failure_count += unit_test_report(name, actual_type == type, "it has its type");
  const char *key = json_key(node);
  const struct json *next = json_next(node);
  const struct json *child = json_first_child(node);
  failure_count += unit_test_report(name, key == NULL && next == NULL && child == NULL, "it stands alone");
  json_destroy(node);
  return failure_count;
}

/**
 * Check a node of each type.
 *
 * @return int
 *   The number of failures.
 */
static int check_every_type(void) {
  struct json *node = json_string("two words");
  int failure_count = check_new_node("json_string()", node, JSON_STRING, "\"two words\"");
  node = json_string("");
  failure_count += check_new_node("json_string() of an empty text", node, JSON_STRING, "\"\"");
  node = json_number(-2.75);
  failure_count += check_new_node("json_number()", node, JSON_NUMBER, "-2.75");
  node = json_bool(1);
  failure_count += check_new_node("json_bool(1)", node, JSON_BOOLEAN, "true");
  node = json_bool(0);
  failure_count += check_new_node("json_bool(0)", node, JSON_BOOLEAN, "false");
  node = json_null();
  failure_count += check_new_node("json_null()", node, JSON_NULL, "null");
  node = json_array();
  failure_count += check_new_node("json_array()", node, JSON_ARRAY, "[]");
  node = json_object();
  return failure_count + check_new_node("json_object()", node, JSON_OBJECT, "{}");
}

/**
 * Check that every number but 0 is true, and that the node holds a 1 for it.
 *
 * @return int
 *   The number of failures.
 */
static int check_other_truths(void) {
  const int values[] = {2, -1, 256};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
    struct json *node = json_bool(values[i]);
    int value = 0;
    int status = json_node_to_bool(node, &value);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "json_bool(%d)", values[i]);
    failure_count += unit_test_report(name, status == 0 && value == 1, "any other number than 0 is true");
    json_destroy(node);
  }
  return failure_count;
}

/**
 * Check that a string has its own copy of the characters.
 *
 * @return int
 *   The number of failures.
 */
static int check_own_copy(void) {
  char text[] = "hello";
  struct json *node = json_string(text);
  text[0] = 'H';
  int failure_count = check_tree_text("json_string() after the text has changed", node, "\"hello\"");
  json_destroy(node);
  return failure_count;
}

/**
 * Check the numbers that JSON has at the ends of the range, and the three that it doesn't.
 *
 * @return int
 *   The number of failures.
 */
static int check_limits_of_numbers(void) {
  const double right_numbers[] = {DBL_MAX, -DBL_MAX, DBL_MIN, -0.0};
  const double wrong_numbers[] = {NAN, INFINITY, -INFINITY};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(right_numbers) / sizeof(right_numbers[0]); i++) {
    struct json *node = json_number(right_numbers[i]);
    double number = 1.0;
    int status = json_node_to_double(node, &number);
    int is_same = unit_test_is_same_number(number, right_numbers[i]);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "json_number(%g)", right_numbers[i]);
    failure_count += unit_test_report(name, status == 0 && is_same != 0, "a finite number is kept as it is");
    json_destroy(node);
  }
  for (size_t i = 0; i < sizeof(wrong_numbers) / sizeof(wrong_numbers[0]); i++) {
    const struct json *node = json_number(wrong_numbers[i]);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "json_number(%g)", wrong_numbers[i]);
    failure_count += unit_test_report(name, node == NULL, "NaN and the infinities are refused");
  }
  return failure_count;
}

/** {@inheritdoc} */
int run_json_create_unit_tests(void) {
  int failure_count = check_every_type();
  failure_count += check_other_truths();
  failure_count += check_own_copy();
  failure_count += check_limits_of_numbers();
  const struct json *node = json_string(NULL);
  failure_count += unit_test_report("json_string()", node == NULL, "a missing text is refused");
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
