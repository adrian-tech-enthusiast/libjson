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
 * @file json_add_unit_tests.c
 * @brief The tests of json_array_add() and json_object_add().
 *
 * A child that isn't taken and not freed shows itself as a block that is left after the group, in
 * main.c.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <test.h>
#include "json_add_unit_tests.h"
#include "tree_checks.h"

/**
 * The number of children in the long array. Walking to its end for each new one would take
 * five thousand million steps.
 */
#define LONG_ARRAY_LENGTH 100000

/**
 * The number of levels in the deep tree. Walking up for each new one would take as many.
 */
#define DEEP_TREE_LEVELS 100000

/**
 * Check that the children stand in the order in which they were added.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_order(void) {
  struct json *array = json_array();
  struct json *number = json_number(1);
  json_array_add(array, number);
  struct json *text = json_string("two");
  json_array_add(array, text);
  struct json *object = json_object();
  json_array_add(array, object);

  // The array has the object already, and the object still takes a member.
  struct json *truth = json_bool(true);
  json_object_add(object, "a", truth);
  struct json *nothing = json_null();
  json_object_add(object, "b", nothing);
  size_t failure_count = check_tree_text("children in their order", array, "[1,\"two\",{\"a\":true,\"b\":null}]");
  json_destroy(&array);
  return failure_count;
}

/**
 * Check that one more member goes into an object that json_decode() made, and into no other.
 *
 * @param const char *document
 *   The object.
 * @param const char *expected
 *   Its text with one more member, "new": 7.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_member_for_document(const char *document, const char *expected) {
  struct json *object = json_decode(document, NULL);
  struct json *number = json_number(7);
  json_object_add(object, "new", number);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "json_object_add() to %s", document);
  size_t failure_count = check_tree_text(name, object, expected);
  json_destroy(&object);
  return failure_count;
}

/**
 * Check that what json_decode() made takes more children at its end.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_decoded_containers(void) {
  size_t failure_count = check_member_for_document("{}", "{\"new\":7}");
  failure_count += check_member_for_document("{\"a\":1}", "{\"a\":1,\"new\":7}");
  failure_count += check_member_for_document("{\"a\":{\"x\":1},\"c\":2}", "{\"a\":{\"x\":1},\"c\":2,\"new\":7}");
  failure_count += check_member_for_document("{\"a\":[]}", "{\"a\":[],\"new\":7}");
  struct json *array = json_decode("[1,[2]]", NULL);
  struct json *object = json_decode("{\"a\":1,\"b\":2}", NULL);
  json_array_add(array, object);
  failure_count += check_tree_text("json_array_add() to a decoded array", array, "[1,[2],{\"a\":1,\"b\":2}]");
  json_destroy(&array);
  return failure_count;
}

/**
 * Check a container that is none, or of the other type: the children are freed, and it is as it
 * was.
 *
 * @param const char *document
 *   The container as a JSON text; NULL for none.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_wrong_container(const char *document) {
  struct json *container = json_decode(document, NULL);
  const char *shown = (document != NULL) ? document : "NULL";
  char name[NAME_SIZE];
  size_t failure_count = 0;
  if (json_type(container) != JSON_ARRAY) {
    struct json *element = json_decode("[1,2]", NULL);
    json_array_add(container, element);
    json_array_add(container, NULL);
    (void)snprintf(name, sizeof(name), "json_array_add() to %s", shown);
    failure_count += check_tree_text(name, container, document);
  }
  if (json_type(container) != JSON_OBJECT) {
    struct json *value = json_decode("[1,2]", NULL);
    json_object_add(container, "a", value);
    json_object_add(container, "a", NULL);
    (void)snprintf(name, sizeof(name), "json_object_add() to %s", shown);
    failure_count += check_tree_text(name, container, document);
  }
  json_destroy(&container);
  return failure_count;
}

/**
 * Check every wrong container.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_wrong_containers(void) {
  const char *const documents[] = {NULL, "\"ab\"", "1.5", "true", "null", "[3]", "{\"b\":3}"};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(documents) / sizeof(documents[0]); i++) {
    failure_count += check_wrong_container(documents[i]);
  }
  return failure_count;
}

/**
 * Check a missing child and a missing name. The first reason is the one that stays.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_missing_arguments(void) {
  struct json *array = json_decode("[1]", NULL);
  json_array_add(array, NULL);
  size_t failure_count = check_remembered_refusal("an array and a missing child", array, JSON_NO_MEMORY, "1");

  // A later child is taken, and the reason stays.
  struct json *number = json_number(2);
  json_array_add(array, number);
  failure_count += check_remembered_refusal("the same array and a right child", array, JSON_NO_MEMORY, "1,2");
  json_destroy(&array);

  struct json *object = json_decode("{\"a\":1}", NULL);
  json_object_add(object, "b", NULL);
  failure_count += check_remembered_refusal("an object and a missing child", object, JSON_NO_MEMORY, "a:1");
  number = json_number(2);
  json_object_add(object, NULL, number);
  failure_count += check_remembered_refusal("the same object and a missing name", object, JSON_NO_MEMORY, "a:1");
  json_destroy(&object);

  object = json_decode("{\"a\":1}", NULL);
  number = json_number(2);
  json_object_add(object, NULL, number);
  failure_count += check_remembered_refusal("an object and a missing name", object, JSON_BAD_ARGUMENT, "a:1");
  json_object_add(object, "b", NULL);
  failure_count += check_remembered_refusal("the same object and a missing child", object, JSON_BAD_ARGUMENT, "a:1");
  json_destroy(&object);
  return failure_count;
}

/**
 * Check that a node inside a container goes into no other one, and stays where it is.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_child_of_another_tree(void) {
  struct json *numbers = json_decode("[10]", NULL);
  struct json *second = json_number(20);
  json_array_add(numbers, second);
  struct json *third = json_number(30);
  json_array_add(numbers, third);
  struct json *array = json_array();
  struct json *object = json_object();
  json_array_add(array, second);
  size_t failure_count = check_remembered_refusal("an element of another array for an array", array, JSON_BAD_ARGUMENT, "");
  json_object_add(object, "a", second);
  failure_count += check_remembered_refusal("an element of an array for an object", object, JSON_BAD_ARGUMENT, "");
  failure_count += check_tree_text("the array that has the element", numbers, "[10,20,30]");
  json_array_add(numbers, second);
  failure_count += check_remembered_refusal("an element of an array for the same array", numbers, JSON_BAD_ARGUMENT, "10,20,30");

  // Another node has no place for a reason, and the child stays where it is.
  json_array_add(third, second);
  failure_count += check_tree_text("a number that was asked to take an element", third, "30");
  size_t count = json_count(numbers);
  failure_count += unit_test_size("the array keeps its elements", count, 3);
  json_destroy(&numbers);
  json_destroy(&array);
  json_destroy(&object);
  return failure_count;
}

/**
 * Check that a tree goes neither into its root nor into something inside of it.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_tree_inside_itself(void) {
  struct json *tree = json_array();
  struct json *first = json_object();
  json_array_add(tree, first);
  struct json *list = json_decode("[1]", NULL);
  json_object_add(first, "a", list);
  struct json *inner_object = json_object();
  json_array_add(list, inner_object);
  size_t failure_count = check_tree_text("a tree before it is added to itself", tree, "[{\"a\":[1,{}]}]");

  // From the inner one to the outer one: a container with a reason has no text, and so each one
  // around it has none.
  json_object_add(inner_object, "b", tree);
  failure_count += check_remembered_refusal("a tree for an object three levels down", inner_object, JSON_BAD_ARGUMENT, "");
  json_array_add(list, tree);
  size_t count = json_count(list);
  failure_count += unit_test_size("a tree for an array two levels down", count, 2);
  json_object_add(first, "b", tree);
  count = json_count(first);
  failure_count += unit_test_size("a tree for an object one level down", count, 1);
  json_array_add(tree, tree);
  count = json_count(tree);
  failure_count += unit_test_size("a tree for itself", count, 1);
  json_destroy(&tree);

  // Without children, a container is compared in another way.
  struct json *empty_array = json_array();
  json_array_add(empty_array, empty_array);
  failure_count += check_remembered_refusal("an empty array for itself", empty_array, JSON_BAD_ARGUMENT, "");
  json_destroy(&empty_array);
  return failure_count;
}

/**
 * Check the names of members: a copy, an empty one, and one that stands twice.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_names(void) {
  char name[] = "name";
  struct json *object = json_object();
  struct json *first = json_number(1);
  json_object_add(object, name, first);
  name[0] = 'N';
  struct json *second = json_number(2);
  json_object_add(object, "", second);
  struct json *third = json_number(3);
  json_object_add(object, "name", third);
  size_t failure_count = check_tree_text("a name that stands twice, and an empty one", object, "{\"name\":1,\"\":2,\"name\":3}");
  const struct json *found = json_find_node(object, "name", '.');
  failure_count += unit_test_report("json_find_node()", "the first one of two equal names is found", found == first);
  json_destroy(&object);
  return failure_count;
}

/**
 * Check a long array, which has to be filled without walking to its end each time.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_long_array(void) {
  struct json *array = json_array();
  for (int i = 0; i < LONG_ARRAY_LENGTH; i++) {
    struct json *number = json_number(i);
    json_array_add(array, number);
  }

  int position = 0;
  int wrong_count = 0;
  for (const struct json *child = json_first_child(array); child != NULL; child = json_next(child)) {
    double number = -1.0;
    enum json_status status = json_node_to_double(child, &number);
    wrong_count += (status == JSON_OK && number == (double)position) ? 0 : 1;
    position++;
  }
  json_destroy(&array);
  return unit_test_report("json_array_add()", "100,000 children stand in their order", wrong_count == 0 && position == LONG_ARRAY_LENGTH);
}

/**
 * Check a deep tree that is built from the outer array to the inner one.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_deep_tree_from_outside(void) {
  struct json *tree = json_array();
  struct json *inner = tree;
  for (int i = 1; i < DEEP_TREE_LEVELS; i++) {
    struct json *array = json_array();
    json_array_add(inner, array);
    inner = array;
  }

  // From here to the root are 100,000 steps, which this one call may take.
  json_array_add(inner, tree);
  size_t failure_count = check_remembered_refusal("the outer one of 100,000 arrays for the inner one", inner, JSON_BAD_ARGUMENT, "");
  json_destroy(&tree);
  return failure_count;
}

/**
 * Check a deep tree that is built from the inner array to the outer one.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_deep_tree_from_inside(void) {
  struct json *tree = build_nested_tree(JSON_ARRAY, DEEP_TREE_LEVELS);
  size_t failure_count = unit_test_report("json_array_add()", "100,000 arrays are built from the inner one", tree != NULL);
  failure_count += check_tree_text("a tree that is too deep for a text", tree, NULL);
  json_destroy(&tree);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_json_add_unit_tests(void) {
  size_t failure_count = check_order();
  failure_count += check_decoded_containers();
  failure_count += check_wrong_containers();
  failure_count += check_missing_arguments();
  failure_count += check_child_of_another_tree();
  failure_count += check_tree_inside_itself();
  failure_count += check_names();
  failure_count += check_long_array();
  failure_count += check_deep_tree_from_outside();
  failure_count += check_deep_tree_from_inside();
  return failure_count;
}
