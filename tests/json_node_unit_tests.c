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
 * @file json_node_unit_tests.c
 * @brief The tests of the functions that look at a node.
 */

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <test.h>
#include "json_node_unit_tests.h"
#include "tree_checks.h"

/**
 * What a variable holds before a call that must leave it alone.
 */
#define UNTOUCHED 4711

/**
 * Check that every function that looks takes NULL, and finds nothing there.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_no_node(void) {
  enum json_type type = json_type(NULL);
  size_t failure_count = unit_test_report("json_type()", "NULL is nothing", type == JSON_NONE);
  const char *key = json_key(NULL);
  failure_count += unit_test_report("json_key()", "NULL has no key", key == NULL);
  const struct json *node = json_first_child(NULL);
  failure_count += unit_test_report("json_first_child()", "NULL has no child", node == NULL);
  node = json_next(NULL);
  failure_count += unit_test_report("json_next()", "nothing follows NULL", node == NULL);
  size_t count = json_count(NULL);
  failure_count += unit_test_report("json_count()", "NULL holds nothing", count == 0);
  const char *text = json_node_to_text(NULL);
  return failure_count + unit_test_report("json_node_to_text()", "NULL has no characters", text == NULL);
}

/**
 * Check a loop over the members of an object: their keys and their values.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_members(void) {
  const char *const keys[] = {"a", "", "c"};
  const char *const texts[] = {"1", "[2,3]", "{\"d\":4}"};
  struct json *object = json_decode("{\"a\":1,\"\":[2,3],\"c\":{\"d\":4}}");
  size_t failure_count = 0;
  size_t count = 0;
  for (const struct json *member = json_first_child(object); member != NULL && count < 3; member = json_next(member)) {
    const char *key = json_key(member);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "json_key() of '%s'", keys[count]);
    failure_count += unit_test_text(name, key, keys[count]);
    (void)snprintf(name, sizeof(name), "the value of '%s'", keys[count]);
    failure_count += check_tree_text(name, member, texts[count]);
    count++;
  }
  failure_count += unit_test_report("json_next()", "it leads through all members", count == 3);
  const struct json *list = json_get_array(object, "");
  const struct json *element = json_first_child(list);
  const char *key = json_key(element);
  failure_count += unit_test_report("json_key()", "an element of an array has none, also inside an object", element != NULL && key == NULL);
  json_destroy(object);
  return failure_count;
}

/**
 * Check the number of children of every kind of node.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_counts(void) {
  const char *const documents[] = {"[]", "[4]", "[4,8,15]", "[null,1,null]", "[[1,2,3],[4]]", "[{\"a\":1,\"b\":2},{}]", "{}", "{\"a\":1}", "{\"a\":1,\"b\":[1,2,3]}", "{\"a\":1,\"a\":2}", "\"text\"", "7", "true", "null"};
  const size_t counts[] = {0, 1, 3, 3, 2, 2, 0, 1, 2, 2, 0, 0, 0, 0};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(documents) / sizeof(documents[0]); i++) {
    struct json *tree = json_decode(documents[i]);
    size_t count = json_count(tree);
    failure_count += unit_test_report("json_count()", documents[i], tree != NULL && count == counts[i]);
    json_destroy(tree);
  }
  return failure_count;
}

/**
 * Check which function reads which type. The others refuse the node, and leave the variable
 * alone.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_values_of_types(void) {
  const char *const documents[] = {"\"12\"", "12", "true", "false", "null", "[12]", "{\"a\":12}", NULL};
  const char *const texts[] = {"12", NULL, NULL, NULL, NULL, NULL, NULL, NULL};
  const int numbers[] = {UNTOUCHED, 12, UNTOUCHED, UNTOUCHED, UNTOUCHED, UNTOUCHED, UNTOUCHED, UNTOUCHED};
  const int truths[] = {UNTOUCHED, UNTOUCHED, 1, 0, UNTOUCHED, UNTOUCHED, UNTOUCHED, UNTOUCHED};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(documents) / sizeof(documents[0]); i++) {
    struct json *node = json_decode(documents[i]);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "the value of %s", (documents[i] != NULL) ? documents[i] : "NULL");
    const char *text = json_node_to_text(node);
    failure_count += unit_test_text(name, text, texts[i]);
    double number = UNTOUCHED;
    int status = json_node_to_double(node, &number);
    failure_count += unit_test_report(name, "json_node_to_double() reads a number only", number == numbers[i] && status == (numbers[i] == UNTOUCHED));
    int whole_number = UNTOUCHED;
    status = json_node_to_int(node, &whole_number);
    failure_count += unit_test_report(name, "json_node_to_int() reads a number only", whole_number == numbers[i] && status == (numbers[i] == UNTOUCHED));
    int truth = UNTOUCHED;
    status = json_node_to_bool(node, &truth);
    failure_count += unit_test_report(name, "json_node_to_bool() reads true and false only", truth == truths[i] && status == (truths[i] == UNTOUCHED));
    json_destroy(node);
  }
  return failure_count;
}

/**
 * Check that a missing place for the value is refused.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_missing_places(void) {
  struct json *number = json_number(1.5);
  int status = json_node_to_double(number, NULL);
  size_t failure_count = unit_test_report("json_node_to_double()", "it refuses to write nowhere", status == 1);
  status = json_node_to_int(number, NULL);
  failure_count += unit_test_report("json_node_to_int()", "it refuses to write nowhere", status == 1);
  struct json *truth = json_bool(1);
  status = json_node_to_bool(truth, NULL);
  failure_count += unit_test_report("json_node_to_bool()", "it refuses to write nowhere", status == 1);
  json_destroy(number);
  json_destroy(truth);
  return failure_count;
}

/**
 * Check the numbers around the limits of an int, and those that have decimals.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_limits_of_int(void) {
  const double numbers[] = {3.0, -3.0, 0.0, -0.0, 2.75, -2.75, 0.5, 1e-300, 2147483647.0, 2147483647.5, 2147483648.0, -2147483648.0, -2147483648.5, -2147483649.0, 1e10, -1e300};
  const int expected[] = {3, -3, 0, 0, UNTOUCHED, UNTOUCHED, UNTOUCHED, UNTOUCHED, INT_MAX, UNTOUCHED, UNTOUCHED, INT_MIN, UNTOUCHED, UNTOUCHED, UNTOUCHED, UNTOUCHED};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(numbers) / sizeof(numbers[0]); i++) {
    struct json *node = json_number(numbers[i]);
    int value = UNTOUCHED;
    int status = json_node_to_int(node, &value);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "the number %.17g", numbers[i]);
    failure_count += unit_test_report("json_node_to_int()", name, value == expected[i] && status == (expected[i] == UNTOUCHED));
    json_destroy(node);
  }
  return failure_count;
}

/** {@inheritdoc} */
size_t run_json_node_unit_tests(void) {
  size_t failure_count = check_no_node();
  failure_count += check_members();
  failure_count += check_counts();
  failure_count += check_values_of_types();
  failure_count += check_missing_places();
  failure_count += check_limits_of_int();
  return failure_count;
}
