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
 * @brief The tests of json_detach() and json_destroy().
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
 * Which child leaves its array, and what stays there.
 */
struct detach_case {

  /**
   * The place of the child in [1,2,3], from 0.
   *
   * @var size_t index.
   */
  size_t index;

  /**
   * The text of the child.
   *
   * @var const char *child_text.
   */
  const char *child_text;

  /**
   * The text of the array when one more child, 4, was added after that.
   *
   * @var const char *array_text.
   */
  const char *array_text;
};

/**
 * Check the loop that moves all children to another array.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_moved_children(void) {
  struct json *array = json_decode("[1,[2],{\"a\":3}]");
  struct json *other_array = json_decode("[0]");
  size_t failure_count = 0;
  size_t moved_count = 0;
  struct json *child = json_first_child(array);

  // Without the count, a json_detach() that leaves the child there would never end the loop.
  while (child != NULL && moved_count < 3) {
    struct json *detached = json_detach(child);
    failure_count += json_array_add(other_array, detached);
    moved_count++;
    child = json_first_child(array);
  }
  failure_count += check_tree_text("the array whose children moved", array, "[]");
  failure_count += check_tree_text("the array that they moved to", other_array, "[0,1,[2],{\"a\":3}]");
  json_destroy(array);
  json_destroy(other_array);
  return failure_count;
}

/**
 * Check json_detach() for the first, the middle and the last child.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_detached_children(void) {
  const struct detach_case cases[] = {{0, "1", "[2,3,4]"}, {1, "2", "[1,3,4]"}, {2, "3", "[1,2,4]"}};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct json *array = json_decode("[1,2,3]");
    struct json *child = json_find_node_by_index(array, cases[i].index);
    struct json *detached = json_detach(child);
    const struct json *next = json_next(detached);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "the child %s", cases[i].child_text);
    failure_count += unit_test_report(name, "json_detach() gives the same node, alone", detached == child && next == NULL);
    struct json *number = json_number(4);
    failure_count += json_array_add(array, number);
    char array_name[NAME_SIZE];
    (void)snprintf(array_name, sizeof(array_name), "the array without %s", cases[i].child_text);
    failure_count += check_tree_text(array_name, array, cases[i].array_text);

    // The child outlives the array.
    json_destroy(array);
    failure_count += check_tree_text(name, detached, cases[i].child_text);
    json_destroy(detached);
  }
  return failure_count;
}

/**
 * Check that a member keeps its key when it leaves, and can go into another container.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_moved_member(void) {
  struct json *object = json_decode("{\"a\":{\"x\":[1]},\"b\":2}");
  struct json *member = json_find_node(object, "a", '.');
  struct json *value = json_detach(member);
  const char *key = json_key(value);
  size_t failure_count = unit_test_text("the key of a detached member", key, "a");
  failure_count += check_tree_text("a detached member", value, "{\"x\":[1]}");
  failure_count += check_tree_text("the object without the member", object, "{\"b\":2}");
  failure_count += json_object_add(object, "c", value);
  failure_count += check_tree_text("the object with it under another name", object, "{\"b\":2,\"c\":{\"x\":[1]}}");
  value = json_detach(value);
  struct json *array = json_array();
  failure_count += json_array_add(array, value);
  failure_count += check_tree_text("an array with it", array, "[{\"x\":[1]}]");
  failure_count += check_tree_text("the object after that", object, "{\"b\":2}");
  json_destroy(array);
  json_destroy(object);
  return failure_count;
}

/**
 * Move a member to the end of another object, under the name that it has.
 *
 * In json_object_add(to, json_key(member), json_detach(member)), the compiler decides which
 * of the two inner calls comes first. Here the caller does.
 *
 * @param struct json *to
 *   The other object.
 * @param struct json *member
 *   The member.
 * @param int asks_first
 *   1 to ask for the key before the member is detached; 0 to ask for it afterwards.
 *
 * @return int
 *   What json_object_add() gives.
 */
static int move_member(struct json *to, struct json *member, int asks_first) {
  const char *early_key = json_key(member);
  struct json *detached = json_detach(member);
  const char *late_key = json_key(detached);
  return json_object_add(to, (asks_first != 0) ? early_key : late_key, detached);
}

/**
 * Check a member that moves to another object under its own name, in both orders.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_member_with_its_key(void) {
  const char *const names[] = {"the key is asked for after json_detach()", "the key is asked for before json_detach()"};
  const char *const from_names[] = {"the object that the member left first", "the object that the member left last"};
  size_t failure_count = 0;
  for (int asks_first = 0; asks_first <= 1; asks_first++) {
    struct json *from = json_decode("{\"first\":1,\"second\":[2]}");
    struct json *to = json_decode("{\"zero\":0}");
    struct json *member = json_find_node(from, "second", '.');
    int status = move_member(to, member, asks_first);
    failure_count += unit_test_report(names[asks_first], "json_object_add() takes the member", status == 0);
    failure_count += check_tree_text(names[asks_first], to, "{\"zero\":0,\"second\":[2]}");
    failure_count += check_tree_text(from_names[asks_first], from, "{\"first\":1}");
    json_destroy(from);
    json_destroy(to);
  }
  return failure_count;
}

/**
 * Check a detached member that goes into an array, and one that goes nowhere. A key that isn't
 * freed shows itself as a block that is left after the group.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_member_without_an_object(void) {
  struct json *object = json_decode("{\"a\":1,\"b\":2,\"c\":3}");
  struct json *member = json_find_node(object, "a", '.');
  struct json *detached = json_detach(member);
  struct json *array = json_array();
  size_t failure_count = json_array_add(array, detached);
  const char *key = json_key(detached);
  failure_count += unit_test_report("json_array_add()", "a member that becomes an element has no key any more", key == NULL);
  failure_count += check_tree_text("an array with a former member", array, "[1]");
  json_destroy(array);

  member = json_find_node(object, "b", '.');
  detached = json_detach(member);
  json_destroy(detached);

  // A member that is refused is freed too, with the key that stands in the same call.
  member = json_find_node(object, "c", '.');
  int status = move_member(NULL, member, 1);
  failure_count += unit_test_report("json_object_add()", "a detached member is refused without an object", status == 1);
  failure_count += check_tree_text("the object that all members left", object, "{}");
  json_destroy(object);
  return failure_count;
}

/**
 * Check json_detach() for the only child, for a root, and for no node.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_detached_rest(void) {
  struct json *array = json_decode("[[1,2]]");
  struct json *child = json_first_child(array);
  child = json_detach(child);
  size_t failure_count = check_tree_text("the array without its only child", array, "[]");
  const struct json *same = json_detach(array);
  failure_count += unit_test_report("json_detach()", "a root stays as it is", same == array);
  failure_count += json_array_add(array, child);
  failure_count += check_tree_text("the array with its child again", array, "[[1,2]]");
  json_destroy(array);
  const struct json *nothing = json_detach(NULL);
  failure_count += unit_test_report("json_detach()", "NULL gives NULL", nothing == NULL);
  return failure_count;
}

/**
 * Check that json_destroy() takes a node out of its tree, wherever it is.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_destroyed_children(void) {
  struct json *tree = json_decode("{\"a\":[1,[2,{\"b\":3}],4],\"c\":\"text\",\"d\":null}");
  struct json *list = json_get_array(tree, "a");
  struct json *inner = json_find_node_by_index(list, 1);
  json_destroy(inner);
  size_t failure_count = check_tree_text("without an inner array", tree, "{\"a\":[1,4],\"c\":\"text\",\"d\":null}");
  struct json *member = json_find_node(tree, "d", '.');
  json_destroy(member);
  failure_count += check_tree_text("without the last member", tree, "{\"a\":[1,4],\"c\":\"text\"}");

  // It is searched again: a wrong search before could have freed it.
  list = json_get_array(tree, "a");
  json_destroy(list);
  failure_count += check_tree_text("without the first member", tree, "{\"c\":\"text\"}");
  member = json_find_node(tree, "c", '.');
  json_destroy(member);
  failure_count += check_tree_text("without any member", tree, "{}");
  json_destroy(tree);
  json_destroy(NULL);
  return failure_count;
}

/**
 * Check that the children of a long array can be freed one by one, from one end.
 *
 * @param int goes_forward
 *   1 to begin with the first child; 0 to begin with the last one.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_long_array(int goes_forward) {
  const char *name = (goes_forward != 0) ? "a long array, freed from its first child on" : "a long array, freed from its last child on";
  struct json **children = allocator_allocate(LARGE_COUNT, sizeof(*children));
  if (children == NULL) {
    return unit_test_report("allocator_allocate()", "there is memory for the children", false);
  }
  struct json *array = json_array();
  size_t failure_count = 0;
  for (size_t i = 0; i < LARGE_COUNT; i++) {
    children[i] = json_null();
    failure_count += json_array_add(array, children[i]);
  }

  // A child that was refused is freed already.
  for (size_t i = 0; i < LARGE_COUNT && failure_count == 0; i++) {
    json_destroy((goes_forward != 0) ? children[i] : children[LARGE_COUNT - 1 - i]);
  }
  failure_count += check_tree_text(name, array, "[]");
  json_destroy(array);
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
  json_destroy(tree);

  tree = build_nested_tree(JSON_ARRAY, LARGE_COUNT);
  struct json *middle = tree;
  for (int i = 0; i < LARGE_COUNT / 2; i++) {
    middle = json_first_child(middle);
  }
  json_destroy(middle);
  size_t level_count = 0;
  for (const struct json *array = tree; array != NULL; array = json_first_child(array)) {
    level_count++;
  }
  failure_count += unit_test_report("json_destroy()", "it frees the inner half of 100,000 levels alone", level_count == LARGE_COUNT / 2);
  json_destroy(tree);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_json_destroy_unit_tests(void) {
  size_t failure_count = check_detached_children();
  failure_count += check_moved_children();
  failure_count += check_moved_member();
  failure_count += check_member_with_its_key();
  failure_count += check_member_without_an_object();
  failure_count += check_detached_rest();
  failure_count += check_destroyed_children();
  failure_count += check_long_array(1);
  failure_count += check_long_array(0);
  failure_count += check_deep_trees();
  return failure_count;
}
