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
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <test.h>
#include "json_node_unit_tests.h"
#include "tree_checks.h"

/**
 * What a variable holds before a call that must write into it in every case.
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
  const char *name = json_name(NULL);
  failure_count += unit_test_report("json_name()", "NULL has no name", name == NULL);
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
 * Check a loop over the members of an object: their names and their values.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_members(void) {
  const char *const names[] = {"a", "", "c"};
  const char *const texts[] = {"1", "[2,3]", "{\"d\":4}"};
  struct json *object = json_decode("{\"a\":1,\"\":[2,3],\"c\":{\"d\":4}}", NULL);
  size_t failure_count = 0;
  size_t count = 0;
  for (const struct json *member = json_first_child(object); member != NULL && count < 3; member = json_next(member)) {
    const char *member_name = json_name(member);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "json_name() of '%s'", names[count]);
    failure_count += unit_test_text(name, member_name, names[count]);
    (void)snprintf(name, sizeof(name), "the value of '%s'", names[count]);
    failure_count += check_tree_text(name, member, texts[count]);
    count++;
  }
  failure_count += unit_test_report("json_next()", "it leads through all members", count == 3);
  const struct json *list = json_find_array(object, "");
  const struct json *element = json_first_child(list);
  const char *name = json_name(element);
  failure_count += unit_test_report("json_name()", "an element of an array has none, also inside an object", element != NULL && name == NULL);
  json_destroy(&object);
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
    struct json *tree = json_decode(documents[i], NULL);
    size_t count = json_count(tree);
    failure_count += unit_test_report("json_count()", documents[i], tree != NULL && count == counts[i]);
    json_destroy(&tree);
  }
  return failure_count;
}

/**
 * Check which function reads which type. The others refuse the node, and give what nobody takes
 * for a value: NaN, INT_MIN, SIZE_MAX and false.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_values_of_types(void) {
  const char *const documents[] = {"\"12\"", "12", "true", "false", "null", "[12]", "{\"a\":12}", NULL};
  const enum json_type types[] = {JSON_STRING, JSON_NUMBER, JSON_BOOLEAN, JSON_BOOLEAN, JSON_NULL, JSON_ARRAY, JSON_OBJECT, JSON_NONE};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(documents) / sizeof(documents[0]); i++) {
    struct json *node = json_decode(documents[i], NULL);
    enum json_type type = json_type(node);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "the value of %s", (documents[i] != NULL) ? documents[i] : "NULL");
    failure_count += unit_test_report(name, "it has its type", type == types[i]);
    const char *text = json_node_to_text(node);
    failure_count += unit_test_text(name, text, (type == JSON_STRING) ? "12" : NULL);

    enum json_status refusal = (node == NULL) ? JSON_BAD_ARGUMENT : JSON_WRONG_TYPE;
    enum json_status expected_status = (type == JSON_NUMBER) ? JSON_OK : refusal;
    double number = UNTOUCHED;
    enum json_status status = json_node_to_double(node, &number);
    bool is_same = unit_test_is_same_number(number, (type == JSON_NUMBER) ? 12.0 : (double)NAN);
    failure_count += unit_test_report(name, "json_node_to_double() reads a number only", is_same && status == expected_status);
    int whole_number = UNTOUCHED;
    status = json_node_to_int(node, &whole_number);
    failure_count += unit_test_report(name, "json_node_to_int() reads a number only", whole_number == ((type == JSON_NUMBER) ? 12 : INT_MIN) && status == expected_status);
    size_t size = UNTOUCHED;
    status = json_node_to_size(node, &size);
    failure_count += unit_test_report(name, "json_node_to_size() reads a number only", size == ((type == JSON_NUMBER) ? 12 : SIZE_MAX) && status == expected_status);

    // The place holds the other value before the call.
    bool is_true = (i != 2);
    status = json_node_to_bool(node, &is_true);
    expected_status = (type == JSON_BOOLEAN) ? JSON_OK : refusal;
    failure_count += unit_test_report(name, "json_node_to_bool() reads true and false only", is_true == (i == 2) && status == expected_status);
    json_destroy(&node);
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
  enum json_status status = json_node_to_double(number, NULL);
  size_t failure_count = unit_test_report("json_node_to_double()", "it refuses to write nowhere", status == JSON_BAD_ARGUMENT);
  status = json_node_to_int(number, NULL);
  failure_count += unit_test_report("json_node_to_int()", "it refuses to write nowhere", status == JSON_BAD_ARGUMENT);
  status = json_node_to_size(number, NULL);
  failure_count += unit_test_report("json_node_to_size()", "it refuses to write nowhere", status == JSON_BAD_ARGUMENT);
  struct json *truth = json_bool(true);
  status = json_node_to_bool(truth, NULL);
  failure_count += unit_test_report("json_node_to_bool()", "it refuses to write nowhere", status == JSON_BAD_ARGUMENT);
  json_destroy(&number);
  json_destroy(&truth);
  return failure_count;
}

/**
 * A number, and what json_node_to_int() makes of it.
 */
struct int_case {

  /**
   * The number.
   *
   * @var double number.
   */
  double number;

  /**
   * What the call gives.
   *
   * @var enum json_status status.
   */
  enum json_status status;

  /**
   * The int. INT_MIN when the number is refused.
   *
   * @var int expected.
   */
  int expected;
};

/**
 * Check the numbers around the limits of an int, those that have decimals, and the three that JSON
 * doesn't have.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_limits_of_int(void) {
  const struct int_case cases[] = {
    {3.0, JSON_OK, 3}, {-3.0, JSON_OK, -3}, {0.0, JSON_OK, 0}, {-0.0, JSON_OK, 0},
    {2.75, JSON_NOT_WHOLE, INT_MIN}, {-2.75, JSON_NOT_WHOLE, INT_MIN}, {0.5, JSON_NOT_WHOLE, INT_MIN}, {1e-300, JSON_NOT_WHOLE, INT_MIN},
    {2147483647.0, JSON_OK, INT_MAX}, {2147483647.5, JSON_NOT_WHOLE, INT_MIN}, {2147483648.0, JSON_TOO_LARGE, INT_MIN},
    {-2147483648.0, JSON_OK, INT_MIN}, {-2147483648.5, JSON_NOT_WHOLE, INT_MIN}, {-2147483649.0, JSON_TOO_SMALL, INT_MIN},
    {1e10, JSON_TOO_LARGE, INT_MIN}, {-1e300, JSON_TOO_SMALL, INT_MIN},

    // Here a double stops to have decimals: 2^52, and the last number with a half before it.
    {4503599627370495.5, JSON_NOT_WHOLE, INT_MIN}, {4503599627370496.0, JSON_TOO_LARGE, INT_MIN}, {-4503599627370495.5, JSON_NOT_WHOLE, INT_MIN},
    {NAN, JSON_NOT_WHOLE, INT_MIN}, {INFINITY, JSON_TOO_LARGE, INT_MIN}, {-INFINITY, JSON_TOO_SMALL, INT_MIN},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct json *node = json_number(cases[i].number);
    int value = UNTOUCHED;
    enum json_status status = json_node_to_int(node, &value);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "the number %.17g", cases[i].number);
    failure_count += unit_test_report("json_node_to_int()", name, value == cases[i].expected && status == cases[i].status);
    json_destroy(&node);
  }
  return failure_count;
}

/**
 * A number, and what json_node_to_size() makes of it.
 */
struct size_case {

  /**
   * The number.
   *
   * @var double number.
   */
  double number;

  /**
   * What the call gives.
   *
   * @var enum json_status status.
   */
  enum json_status status;

  /**
   * The size. SIZE_MAX when the number is refused.
   *
   * @var size_t expected.
   */
  size_t expected;
};

/**
 * Check the numbers around the limits of a size, those that have decimals, and the three that JSON
 * doesn't have.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_limits_of_size(void) {
  const struct size_case cases[] = {
    {0.0, JSON_OK, 0}, {-0.0, JSON_OK, 0}, {1.0, JSON_OK, 1}, {3.0, JSON_OK, 3},
    {2147483648.0, JSON_OK, 2147483648U}, {(double)JSON_LARGEST_WHOLE, JSON_OK, JSON_LARGEST_WHOLE},
    {9007199254740992.0, JSON_TOO_LARGE, SIZE_MAX}, {1e300, JSON_TOO_LARGE, SIZE_MAX}, {INFINITY, JSON_TOO_LARGE, SIZE_MAX},
    {-1.0, JSON_TOO_SMALL, SIZE_MAX}, {-INFINITY, JSON_TOO_SMALL, SIZE_MAX},
    {2.75, JSON_NOT_WHOLE, SIZE_MAX}, {-0.5, JSON_NOT_WHOLE, SIZE_MAX}, {NAN, JSON_NOT_WHOLE, SIZE_MAX},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct json *node = json_number(cases[i].number);
    size_t value = UNTOUCHED;
    enum json_status status = json_node_to_size(node, &value);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "the number %.17g", cases[i].number);
    failure_count += unit_test_report("json_node_to_size()", name, value == cases[i].expected && status == cases[i].status);
    json_destroy(&node);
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
  failure_count += check_limits_of_size();
  return failure_count;
}
