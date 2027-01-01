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
 * @file json_add_member_unit_tests.c
 * @brief The tests of the functions that add a member.
 */

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <test.h>
#include "json_add_member_unit_tests.h"
#include "tree_checks.h"

/**
 * Add a member of each type to an object.
 *
 * @param struct json *object
 *   The object, or another node, or NULL.
 * @param const char *name
 *   The name for each member; NULL for a name of its own.
 * @param const char *text
 *   The text of the member that is a text.
 *
 * @return size_t
 *   How many of the two new containers were given back.
 */
static size_t add_all(struct json *object, const char *name, const char *text) {
  json_add_double(object, (name != NULL) ? name : "rate", 0.5);
  json_add_int(object, (name != NULL) ? name : "least", INT_MIN);
  json_add_size(object, (name != NULL) ? name : "size", JSON_LARGEST_WHOLE);
  json_add_text(object, (name != NULL) ? name : "text", text);
  json_add_bool(object, (name != NULL) ? name : "yes", true);
  json_add_bool(object, (name != NULL) ? name : "no", false);
  struct json *array = json_add_array(object, (name != NULL) ? name : "array");
  struct json *number = json_number(1);
  json_array_add(array, number);
  struct json *inner_object = json_add_object(object, (name != NULL) ? name : "object");
  json_add_int(inner_object, "a", 1);
  return (size_t)(array != NULL) + (size_t)(inner_object != NULL);
}

/**
 * Check what each call adds, and that the two containers can be filled.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_members(void) {
  struct json *object = json_object();
  size_t container_count = add_all(object, NULL, "abc");
  size_t failure_count = unit_test_size("the new array and the new object", container_count, 2);
  failure_count += check_tree_text("a member of each type", object, "{\"rate\":0.5,\"least\":-2147483648,\"size\":9007199254740991,\"text\":\"abc\",\"yes\":true,\"no\":false,\"array\":[1],\"object\":{\"a\":1}}");
  json_destroy(&object);

  object = json_object();
  container_count = add_all(object, "", "");
  failure_count += unit_test_size("the containers under one name", container_count, 2);
  failure_count += check_tree_text("members with one empty name", object, "{\"\":0.5,\"\":-2147483648,\"\":9007199254740991,\"\":\"\",\"\":true,\"\":false,\"\":[1],\"\":{\"a\":1}}");
  json_destroy(&object);
  return failure_count;
}

/**
 * Check what an object remembers of a member that it could not take.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_remembered(void) {
  struct json *object = json_object();
  json_add_int(object, "first", 1);
  json_add_text(object, "text", NULL);
  json_add_size(object, "size", (size_t)JSON_LARGEST_WHOLE + 1);
  size_t failure_count = check_remembered_refusal("a missing text", object, JSON_BAD_ARGUMENT, "first:1");
  json_destroy(&object);

  object = json_object();
  json_add_size(object, "size", (size_t)JSON_LARGEST_WHOLE + 1);
  json_add_text(object, "text", NULL);
  json_add_size(object, "last", 2);
  failure_count += check_remembered_refusal("a size that no double holds", object, JSON_TOO_LARGE, "last:2");
  json_destroy(&object);

  object = json_object();
  const struct json *container = json_add_array(object, NULL);
  failure_count += unit_test_report("json_add_array()", "without a name, there is no array", container == NULL);
  container = json_add_object(object, NULL);
  failure_count += unit_test_report("json_add_object()", "without a name, there is no object", container == NULL);
  failure_count += check_remembered_refusal("containers without a name", object, JSON_BAD_ARGUMENT, "");
  json_destroy(&object);

  object = json_object();
  json_add_double(object, NULL, 1.0);
  failure_count += check_remembered_refusal("a number without a name", object, JSON_BAD_ARGUMENT, "");
  json_destroy(&object);
  return failure_count;
}

/**
 * Check the reasons that json_encode() gives for a size that is too large.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_reasons(void) {
  struct json *object = json_object();
  json_add_size(object, "size", SIZE_MAX);
  struct json_error error = {.status = JSON_OK};
  const char *text = json_encode(object, &error);
  size_t failure_count = unit_test_report("a size in an object without a name", "there is no text", text == NULL && error.status == JSON_TOO_LARGE);
  failure_count += unit_test_text("a size in an object without a name", error.reason, "a size above 9007199254740991 was added");
  json_destroy(&object);

  object = json_object();
  struct json *inner_object = json_add_object(object, "sizes");
  json_add_size(inner_object, "size", SIZE_MAX);
  text = json_encode(object, &error);
  failure_count += unit_test_report("a size in an object with a name", "there is no text", text == NULL && error.status == JSON_TOO_LARGE);
  failure_count += unit_test_text("a size in an object with a name", error.reason, "the member \"sizes\" got a size above 9007199254740991");
  json_destroy(&object);
  return failure_count;
}

/**
 * Check that nothing happens to what is no object.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_other_nodes(void) {
  size_t container_count = add_all(NULL, NULL, "abc");
  size_t failure_count = unit_test_size("members for NULL", container_count, 0);
  struct json *array = json_decode("[1,[2]]", NULL);
  container_count = add_all(array, NULL, NULL);
  failure_count += unit_test_size("members for an array", container_count, 0);
  json_add_size(array, "size", SIZE_MAX);
  failure_count += check_tree_text("an array that was asked to take members", array, "[1,[2]]");
  json_destroy(&array);
  struct json *number = json_number(1);
  container_count = add_all(number, NULL, "abc");
  failure_count += unit_test_size("members for a number", container_count, 0);
  failure_count += check_tree_text("a number that was asked to take members", number, "1");
  json_destroy(&number);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_json_add_member_unit_tests(void) {
  size_t failure_count = check_members();
  failure_count += check_remembered();
  failure_count += check_reasons();
  failure_count += check_other_nodes();
  return failure_count;
}
