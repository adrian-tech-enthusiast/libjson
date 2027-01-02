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
 * @file json_refusal_unit_tests.c
 * @brief The tests of the trees that can't be written: json_encode() says why, and which member it
 *   is.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "json_refusal_unit_tests.h"
#include "tree_checks.h"

/**
 * The most bytes of a name that a reason shows.
 */
#define MOST_SHOWN_BYTES 79

/**
 * What follows the name of a member in the two reasons that have one.
 */
#define NUMBER_REASON "has a number that isn't finite"
#define CHILD_REASON "got a child without a name or a value, or one that is in a tree"

/**
 * Put a node into a new object.
 *
 * @param const char *name
 *   Its name there.
 * @param struct json *child
 *   The node.
 *
 * @return struct json*
 *   The object, which json_destroy() frees with the node.
 */
static struct json* put_into_object(const char *name, struct json *child) {
  struct json *object = json_object();
  json_object_add(object, name, child);
  return object;
}

/**
 * Put a node into a new array.
 *
 * @param struct json *child
 *   The node.
 *
 * @return struct json*
 *   The array, which json_destroy() frees with the node.
 */
static struct json* put_into_array(struct json *child) {
  struct json *array = json_array();
  json_array_add(array, child);
  return array;
}

/**
 * Put a number that isn't finite into a new object.
 *
 * @param const char *name
 *   Its name there.
 *
 * @return struct json*
 *   The object, which json_destroy() frees.
 */
static struct json* build_wrong_member(const char *name) {
  struct json *number = json_number(NAN);
  return put_into_object(name, number);
}

/**
 * Check what json_encode() says about a tree that can't be written. Then free the tree.
 *
 * @param const char *name
 *   What the tree is, for the report.
 * @param struct json *tree
 *   The tree, or NULL.
 * @param enum json_status status
 *   The right status.
 * @param const char *reason
 *   The right reason.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refusal(const char *name, struct json *tree, enum json_status status, const char *reason) {
  struct json_error error = {.status = JSON_OK, .line = 7, .column = 7, .system_error = 7};
  char *text = json_encode(tree, &error);
  bool has_place = error.line + error.column != 0 || error.system_error != 0;
  size_t failure_count = unit_test_report(name, "there is no text, and the status says why", text == NULL && error.status == status && !has_place);
  failure_count += unit_test_text(name, error.reason, reason);
  allocator_free(text);

  // A caller who doesn't want the reason gives no place for it.
  text = json_encode(tree, NULL);
  failure_count += unit_test_report(name, "it is refused without a place for the reason too", text == NULL);
  allocator_free(text);
  json_destroy(&tree);
  return failure_count;
}

/**
 * Check where a number can be that isn't finite: the nearest name is the one in the reason.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_numbers(void) {
  struct json *tree = json_number(NAN);
  size_t failure_count = check_refusal("NaN alone", tree, JSON_NOT_FINITE, "a number isn't finite");
  tree = json_number(-INFINITY);
  tree = put_into_array(tree);
  failure_count += check_refusal("an infinite number in an array", tree, JSON_NOT_FINITE, "a number isn't finite");
  tree = json_number(INFINITY);
  tree = put_into_object("port", tree);
  failure_count += check_refusal("an infinite number in a member", tree, JSON_NOT_FINITE, "the member \"port\" " NUMBER_REASON);
  tree = json_number(NAN);
  tree = put_into_array(tree);
  tree = put_into_array(tree);
  tree = put_into_object("weights", tree);
  failure_count += check_refusal("NaN in the arrays of a member", tree, JSON_NOT_FINITE, "the member \"weights\" " NUMBER_REASON);
  tree = build_wrong_member("inner");
  tree = put_into_object("outer", tree);
  failure_count += check_refusal("NaN in a member of a member", tree, JSON_NOT_FINITE, "the member \"inner\" " NUMBER_REASON);

  // The first one of two is reported, and the right one before it isn't.
  tree = json_decode("{\"first\":1}", NULL);
  struct json *second = json_number(NAN);
  json_object_add(tree, "second", second);
  struct json *third = json_number(NAN);
  json_object_add(tree, "third", third);
  return failure_count + check_refusal("NaN in two of three members", tree, JSON_NOT_FINITE, "the member \"second\" " NUMBER_REASON);
}

/**
 * Check how a name is shown: without its control characters, and with its first bytes only.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_shown_names(void) {
  struct json *tree = build_wrong_member("");
  size_t failure_count = check_refusal("an empty name", tree, JSON_NOT_FINITE, "the member \"\" " NUMBER_REASON);
  tree = build_wrong_member("a\tb\x1b[1m\xc2\x85" "c\xc3\xa9");
  failure_count += check_refusal("a name with control characters", tree, JSON_NOT_FINITE, "the member \"a b [1m c\xc3\xa9\" " NUMBER_REASON);

  char name[MOST_SHOWN_BYTES + 2];
  memset(name, 'n', sizeof(name) - 1);
  name[sizeof(name) - 1] = '\0';
  char expected[JSON_REASON_SIZE];
  (void)snprintf(expected, sizeof(expected), "the member \"%.*s\" %s", MOST_SHOWN_BYTES, name, NUMBER_REASON); // It fits.
  tree = build_wrong_member(name);
  failure_count += check_refusal("a name with one byte too many", tree, JSON_NOT_FINITE, expected);

  // A letter of two bytes whose second one has no room is left away as a whole.
  memcpy(&name[MOST_SHOWN_BYTES - 1], "\xc3\xa9", sizeof("\xc3\xa9"));
  (void)snprintf(expected, sizeof(expected), "the member \"%.*s\" %s", MOST_SHOWN_BYTES - 1, name, NUMBER_REASON); // It fits.
  tree = build_wrong_member(name);
  return failure_count + check_refusal("a name that is cut at a letter of two bytes", tree, JSON_NOT_FINITE, expected);
}

/**
 * Check children that an array or an object could not take.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_children(void) {
  struct json *tree = put_into_array(NULL);
  size_t failure_count = check_refusal("an array and no child", tree, JSON_NO_MEMORY, "there is not enough memory");
  tree = put_into_object("list", NULL);
  tree = put_into_object("outer", tree);
  failure_count += check_refusal("an object and no child", tree, JSON_NO_MEMORY, "there is not enough memory");

  struct json *number = json_number(1);
  struct json *owner = put_into_array(number);
  tree = put_into_array(number);
  failure_count += check_refusal("an array and a child of another one", tree, JSON_BAD_ARGUMENT, "a child was added without a name or a value, or it is in a tree already");
  tree = put_into_array(number);
  char name[MOST_SHOWN_BYTES + 1];
  memset(name, 'n', sizeof(name) - 1);
  name[sizeof(name) - 1] = '\0';
  tree = put_into_object(name, tree);
  char expected[JSON_REASON_SIZE];
  (void)snprintf(expected, sizeof(expected), "the member \"%s\" %s", name, CHILD_REASON); // It fits.
  failure_count += check_refusal("a member and a child of another one, in the longest reason", tree, JSON_BAD_ARGUMENT, expected);
  json_destroy(&owner);

  number = json_number(1);
  tree = put_into_object(NULL, number);
  return failure_count + check_refusal("an object and a child without a name", tree, JSON_BAD_ARGUMENT, "a child was added without a name or a value, or it is in a tree already");
}

/**
 * Check a tree that is too deep, no tree, and the error after a tree that is right.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_other_trees(void) {
  struct json *tree = build_nested_tree(JSON_ARRAY, JSON_MAX_DEPTH + 1);
  size_t failure_count = check_refusal("513 arrays inside each other", tree, JSON_TOO_LARGE, "arrays and objects lie too deep inside each other");
  failure_count += check_refusal("no tree", NULL, JSON_BAD_ARGUMENT, "there is no node");

  tree = json_decode("[1]", NULL);
  struct json_error error = {.status = JSON_NO_MEMORY, .line = 7, .column = 7, .system_error = 7, .reason = "as before"};
  char *text = json_encode(tree, &error);
  bool is_empty = error.line + error.column == 0 && error.system_error == 0 && error.reason[0] == '\0';
  failure_count += unit_test_report("json_encode()", "after a right tree, the error says so, and nothing else", text != NULL && error.status == JSON_OK && is_empty);
  allocator_free(text);
  json_destroy(&tree);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_json_refusal_unit_tests(void) {
  size_t failure_count = check_numbers();
  failure_count += check_shown_names();
  failure_count += check_children();
  failure_count += check_other_trees();
  return failure_count;
}
