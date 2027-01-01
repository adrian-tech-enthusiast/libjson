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
 * @file json_destroy_unit_tests.c
 * @brief The tests of json_destroy().
 *
 * What isn't freed shows itself as a block that is left after the group, in main.c.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <allocator.h>
#include <test.h>
#include "json_destroy_unit_tests.h"
#include "tree_checks.h"

/**
 * The number of children in the long array, and of levels in the deep tree. Looking for a
 * child from the start of its array would take five thousand million steps.
 */
#define LARGE_COUNT 100000

/**
 * The number of children in the short array.
 */
#define CHILD_COUNT 3

/**
 * Check the array [1,2,3] when one of its children is freed, and one more is added after that.
 *
 * @param size_t index
 *   The place of the child, from 0.
 * @param const char *expected
 *   The text of the array after both.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_destroyed_child(size_t index, const char *expected) {
  struct json *array = json_array();
  struct json *children[CHILD_COUNT];
  for (int i = 0; i < CHILD_COUNT; i++) {
    children[i] = json_number(i + 1);
    json_array_add(array, children[i]);
  }
  json_destroy(&children[index]);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "json_destroy() of the child %zu", index + 1);
  size_t failure_count = unit_test_report(name, "the pointer is NULL then", children[index] == NULL);
  size_t count = json_count(array);
  failure_count += unit_test_report(name, "the others stay", count == CHILD_COUNT - 1);
  struct json *number = json_number(4);
  json_array_add(array, number);
  failure_count += check_tree_text(name, array, expected);
  json_destroy(&array);
  return failure_count;
}

/**
 * Check the only child of an array, whose place another one takes, and a pointer without a node.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_destroyed_rest(void) {
  struct json *array = json_array();
  struct json *child = json_decode("[1,2]", NULL);
  json_array_add(array, child);
  json_destroy(&child);
  size_t failure_count = check_tree_text("the array without its only child", array, "[]");
  child = json_decode("[3]", NULL);
  json_array_add(array, child);
  failure_count += check_tree_text("the array with another child", array, "[[3]]");
  json_destroy(&array);
  failure_count += unit_test_null("the pointer to a tree that is freed", array);

  // Nothing happens for a pointer that is NULL already, and for no pointer.
  json_destroy(&array);
  json_destroy(NULL);
  return failure_count;
}

/**
 * Check that json_destroy() takes a node out of its tree, wherever it is.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_destroyed_children(void) {
  struct json *tree = json_object();
  struct json *list = json_decode("[1]", NULL);
  struct json *inner = json_decode("[2,{\"b\":3}]", NULL);
  json_array_add(list, inner);
  struct json *number = json_number(4);
  json_array_add(list, number);
  json_object_add(tree, "a", list);
  struct json *text = json_string("text");
  json_object_add(tree, "c", text);
  struct json *nothing = json_null();
  json_object_add(tree, "d", nothing);
  size_t failure_count = check_tree_text("a tree with all its members", tree, "{\"a\":[1,[2,{\"b\":3}],4],\"c\":\"text\",\"d\":null}");
  json_destroy(&inner);
  failure_count += check_tree_text("without an inner array", tree, "{\"a\":[1,4],\"c\":\"text\",\"d\":null}");
  json_destroy(&nothing);
  failure_count += check_tree_text("without the last member", tree, "{\"a\":[1,4],\"c\":\"text\"}");
  json_destroy(&list);
  failure_count += check_tree_text("without the first member", tree, "{\"c\":\"text\"}");
  json_destroy(&text);
  failure_count += check_tree_text("without any member", tree, "{}");
  json_destroy(&tree);
  return failure_count;
}

/**
 * Check that the children of a long array can be freed one by one, from one end.
 *
 * @param bool goes_forward
 *   True to begin with the first child, and false to begin with the last one.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_long_array(bool goes_forward) {
  const char *name = goes_forward ? "a long array, freed from its first child on" : "a long array, freed from its last child on";
  struct json **children = allocator_allocate(LARGE_COUNT, sizeof(*children));
  if (children == NULL) {
    return unit_test_report("allocator_allocate()", "there is memory for the children", false);
  }
  struct json *array = json_array();
  for (size_t i = 0; i < LARGE_COUNT; i++) {
    children[i] = json_null();
    json_array_add(array, children[i]);
  }
  for (size_t i = 0; i < LARGE_COUNT; i++) {
    size_t place = goes_forward ? i : LARGE_COUNT - 1 - i;
    json_destroy(&children[place]);
  }
  size_t failure_count = check_tree_text(name, array, "[]");
  json_destroy(&array);
  allocator_free(children);
  return failure_count;
}

/**
 * Check that a deep tree is freed, in one piece and in two.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_deep_trees(void) {
  struct json *tree = build_nested_tree(JSON_ARRAY, LARGE_COUNT);
  size_t failure_count = unit_test_report("json_destroy()", "it frees 100,000 levels", tree != NULL);
  json_destroy(&tree);

  struct json *middle = build_nested_tree(JSON_ARRAY, LARGE_COUNT / 2);
  tree = middle;
  for (int i = 0; i < LARGE_COUNT / 2; i++) {
    struct json *outer = json_array();
    json_array_add(outer, tree);
    tree = outer;
  }
  json_destroy(&middle);
  size_t level_count = 0;
  for (const struct json *array = tree; array != NULL; array = json_first_child(array)) {
    level_count++;
  }
  failure_count += unit_test_report("json_destroy()", "it frees the inner half of 100,000 levels alone", level_count == LARGE_COUNT / 2);
  json_destroy(&tree);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_json_destroy_unit_tests(void) {
  size_t failure_count = check_destroyed_child(0, "[2,3,4]");
  failure_count += check_destroyed_child(1, "[1,3,4]");
  failure_count += check_destroyed_child(2, "[1,2,4]");
  failure_count += check_destroyed_rest();
  failure_count += check_destroyed_children();
  failure_count += check_long_array(true);
  failure_count += check_long_array(false);
  failure_count += check_deep_trees();
  return failure_count;
}
