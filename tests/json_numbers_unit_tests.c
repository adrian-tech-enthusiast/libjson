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
 * @file json_numbers_unit_tests.c
 * @brief The tests of the node that holds an array of numbers.
 */

#include <float.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "json_numbers_unit_tests.h"
#include "tree_checks.h"

/**
 * Numbers whose text has each form: short and long, whole, tiny and huge, and below 0.
 */
static const double sample[] = {0.0, -0.0, 1.0, -1.5, 0.1, 1.0 / 3.0, 9007199254740991.0, 1e22, 1e-7, 5e-324, DBL_MAX, -DBL_MAX};

/**
 * How many they are.
 */
#define SAMPLE_COUNT (sizeof(sample) / sizeof(sample[0]))

/**
 * Tell whether a node has these numbers, to the last bit.
 *
 * @param const struct json *node
 *   The node.
 * @param const double *expected
 *   The numbers.
 * @param size_t count
 *   How many there are.
 *
 * @return bool
 *   True when it is a node of JSON_NUMBERS with the same numbers, in an array of its own. Without
 *   any, it has to give NULL.
 */
static bool has_numbers(const struct json *node, const double *expected, size_t count) {
  enum json_type type = json_type(node);
  if (type != JSON_NUMBERS || json_count(node) != count) {
    return false;
  }
  const double *numbers = json_node_to_numbers(node);
  if (count == 0) {
    return numbers == NULL;
  }
  return numbers != NULL && numbers != expected && memcmp(numbers, expected, count * sizeof(*numbers)) == 0;
}

/**
 * Write numbers as a text in the way of an array with a node for each one.
 *
 * @param const double *numbers
 *   The numbers.
 * @param size_t count
 *   How many there are.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free().
 */
static char* encode_one_by_one(const double *numbers, size_t count) {
  struct json *array = json_array();
  for (size_t i = 0; i < count; i++) {
    struct json *number = json_number(numbers[i]);
    json_array_add(array, number);
  }
  char *text = json_encode(array, NULL);
  json_destroy(&array);
  return text;
}

/**
 * Check what a node of numbers gives, for each count from 0 on, and that its text is the one of an
 * array with a node for each number.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_values(void) {
  size_t failure_count = 0;
  for (size_t count = 0; count <= SAMPLE_COUNT; count++) {
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "json_numbers() of %zu", count);
    double numbers[SAMPLE_COUNT];
    memcpy(numbers, sample, sizeof(numbers));
    struct json *node = json_numbers(numbers, count);
    memset(numbers, 0, sizeof(numbers));

    bool is_right = has_numbers(node, sample, count);
    failure_count += unit_test_report(name, "it has its type, its count and a copy of its own", is_right);
    char *expected = encode_one_by_one(sample, count);
    failure_count += check_tree_text(name, node, expected);
    allocator_free(expected);
    json_destroy(&node);
  }
  return failure_count;
}

/**
 * Check calls that give no node, and nodes that have no numbers.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_nothing(void) {
  struct json *node = json_numbers(NULL, 1);
  size_t failure_count = unit_test_report("json_numbers()", "a count without numbers gives no node", node == NULL);
  node = json_numbers(sample, SIZE_MAX);
  failure_count += unit_test_report("json_numbers()", "a count that no memory can hold gives no node", node == NULL);
  node = json_numbers(NULL, 0);
  failure_count += check_tree_text("json_numbers() of NULL and 0", node, "[]");
  json_destroy(&node);

  const double *numbers = json_node_to_numbers(NULL);
  failure_count += unit_test_report("json_node_to_numbers()", "NULL has no numbers", numbers == NULL);
  const char *const documents[] = {"[1,2]", "{\"a\":1}", "1", "\"1\"", "true", "null"};
  for (size_t i = 0; i < sizeof(documents) / sizeof(documents[0]); i++) {
    struct json *tree = json_decode(documents[i], NULL);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "json_node_to_numbers() of %s", documents[i]);
    numbers = json_node_to_numbers(tree);
    failure_count += unit_test_report(name, "it is another type, and has none", numbers == NULL);
    json_destroy(&tree);
  }
  return failure_count;
}

/**
 * Check that a node of numbers is no array, no number and no text for the other calls.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_other_calls(void) {
  struct json *object = json_object();
  json_add_numbers(object, "list", sample, 3);
  const struct json *node = json_find(object, "list");
  const struct json *child = json_first_child(node);
  const struct json *array = json_find_array(object, "list");
  size_t failure_count = unit_test_report("json_first_child() and json_find_array()", "numbers in one block have no nodes, and are no array", child == NULL && array == NULL);
  const struct json *element = json_find_element(node, 0);
  const char *text = json_node_to_text(node);
  failure_count += unit_test_report("json_find_element() and json_node_to_text()", "there is no element and no text", element == NULL && text == NULL);
  double number = 7.5;
  enum json_status status = json_node_to_double(node, &number);
  bool is_refused = isnan(number) && status == JSON_WRONG_TYPE;
  failure_count += unit_test_report("json_node_to_double()", "a whole array is no number", is_refused);
  struct json_error error = {.status = JSON_OK};
  status = json_read_array(object, "list", &array, &error);
  failure_count += unit_test_report("json_read_array()", "numbers in one block are refused", status == JSON_WRONG_TYPE && array == NULL);
  failure_count += unit_test_text("json_read_array()", error.reason, "the member \"list\" is a list of numbers, which json_read_numbers() reads");
  json_destroy(&object);

  // It can't take a child, so the child is freed.
  struct json *numbers = json_numbers(sample, 3);
  struct json *new_number = json_number(1);
  json_array_add(numbers, new_number);
  new_number = json_number(1);
  json_object_add(numbers, "a", new_number);
  json_add_numbers(numbers, "a", sample, 1);
  failure_count += check_tree_text("numbers that were asked to take a child", numbers, "[0,-0,1]");
  json_destroy(&numbers);
  return failure_count;
}

/**
 * Check numbers inside of a tree: between other nodes, after one of them is freed, and after the
 * text was read again.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_in_tree(void) {
  struct json *tree = json_array();
  struct json *first = json_numbers(&sample[2], 2);
  struct json *middle = json_numbers(NULL, 0);
  struct json *object = json_object();
  json_add_int(object, "a", 1);
  json_add_numbers(object, "b", &sample[3], 1);
  json_add_numbers(object, "", NULL, 0);
  json_array_add(tree, first);
  json_array_add(tree, middle);
  json_array_add(tree, object);
  size_t failure_count = check_tree_text("numbers in an array and in an object", tree, "[[1,-1.5],[],{\"a\":1,\"b\":[-1.5],\"\":[]}]");
  bool is_same = is_same_after_reading(tree);
  failure_count += unit_test_report("numbers in an array and in an object", "the text is the same after it was read", is_same);
  json_destroy(&middle);
  failure_count += check_tree_text("the tree without its second child", tree, "[[1,-1.5],{\"a\":1,\"b\":[-1.5],\"\":[]}]");
  json_destroy(&first);
  failure_count += check_tree_text("the tree without its first child", tree, "[{\"a\":1,\"b\":[-1.5],\"\":[]}]");

  char *text = json_encode(tree, NULL);
  json_destroy(&tree);
  tree = json_decode(text, NULL);
  allocator_free(text);
  const struct json *read_object = json_first_child(tree);
  const struct json *array = json_find_array(read_object, "b");
  enum json_type type = json_type(array);
  failure_count += unit_test_report("json_decode()", "the numbers come back as an array with nodes", type == JSON_ARRAY);
  json_destroy(&tree);
  return failure_count;
}

/**
 * Check a number that isn't finite, at each place of the list.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_not_finite(void) {
  const double wrong_numbers[] = {NAN, INFINITY, -INFINITY};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(wrong_numbers) / sizeof(wrong_numbers[0]); i++) {
    double numbers[] = {1.0, 2.0, 3.0};
    numbers[i] = wrong_numbers[i];
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "json_encode() of %g at place %zu", wrong_numbers[i], i);
    struct json_error error = {.status = JSON_OK};
    struct json *node = json_numbers(numbers, 3);
    bool is_kept = has_numbers(node, numbers, 3);
    const char *text = json_encode(node, &error);
    failure_count += unit_test_report(name, "the node keeps it, and it can't be written", is_kept && text == NULL && error.status == JSON_NOT_FINITE);
    failure_count += unit_test_text(name, error.reason, "a number isn't finite");
    json_destroy(&node);

    (void)snprintf(name, sizeof(name), "json_encode() of %g at place %zu of a member", wrong_numbers[i], i);
    struct json *object = json_object();
    json_add_numbers(object, "weights", numbers, 3);
    text = json_encode(object, &error);
    failure_count += unit_test_report(name, "it can't be written", text == NULL && error.status == JSON_NOT_FINITE);
    failure_count += unit_test_text(name, error.reason, "the member \"weights\" has a number that isn't finite");
    json_destroy(&object);
  }
  return failure_count;
}

/**
 * Check that the numbers count as one level of the depth.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_depth(void) {
  struct json *tree = json_numbers(sample, 1);
  for (size_t i = 1; i < JSON_MAX_DEPTH; i++) {
    struct json *array = json_array();
    json_array_add(array, tree);
    tree = array;
  }
  bool is_same = is_same_after_reading(tree);
  size_t failure_count = unit_test_report("numbers at the last level", "the text is the same after it was read", is_same);

  struct json *outer_array = json_array();
  json_array_add(outer_array, tree);
  struct json_error error = {.status = JSON_OK};
  const char *text = json_encode(outer_array, &error);
  failure_count += unit_test_report("numbers one level deeper", "they can't be written", text == NULL && error.status == JSON_TOO_LARGE);
  failure_count += unit_test_text("numbers one level deeper", error.reason, "arrays and objects lie too deep inside each other");
  json_destroy(&outer_array);
  return failure_count;
}

/**
 * Check json_add_numbers() without numbers, without a name and without an object.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_wrong_members(void) {
  struct json *object = json_object();
  json_add_int(object, "first", 1);
  json_add_numbers(object, "list", NULL, 1);
  size_t failure_count = check_remembered_refusal("a count without numbers", object, JSON_BAD_ARGUMENT, "first:1");
  json_destroy(&object);

  object = json_object();
  json_add_numbers(object, NULL, sample, 1);
  failure_count += check_remembered_refusal("numbers without a name", object, JSON_BAD_ARGUMENT, "");
  json_destroy(&object);

  object = json_object();
  json_add_numbers(object, "list", sample, SIZE_MAX);
  failure_count += check_remembered_refusal("numbers that no memory can hold", object, JSON_NO_MEMORY, "");
  json_destroy(&object);

  // Nothing may be left of them.
  json_add_numbers(NULL, "list", sample, 1);
  json_add_numbers(NULL, "list", NULL, 1);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_json_numbers_unit_tests(void) {
  size_t failure_count = check_values();
  failure_count += check_nothing();
  failure_count += check_other_calls();
  failure_count += check_in_tree();
  failure_count += check_not_finite();
  failure_count += check_depth();
  failure_count += check_wrong_members();
  return failure_count;
}
