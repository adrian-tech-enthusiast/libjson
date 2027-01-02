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
 * @file json_check_members_unit_tests.c
 * @brief The tests of json_check_members().
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <test.h>
#include "json_check_members_unit_tests.h"
#include "tree_checks.h"

/**
 * The names that the program knows in these tests.
 */
static const char *const known_names[] = {"port", "path", ""};

/**
 * How many they are.
 */
#define KNOWN_COUNT (sizeof(known_names) / sizeof(known_names[0]))

/**
 * The most names that a list can have.
 */
#define MOST_NAMES ((size_t)PTRDIFF_MAX / sizeof(known_names[0]))

/**
 * An object, and the member that is refused.
 */
struct object_case {

  /**
   * The text of the object.
   *
   * @var const char *document.
   */
  const char *document;

  /**
   * The status that is expected.
   *
   * @var enum json_status status.
   */
  enum json_status status;

  /**
   * The place of the wrong member, from 0. SIZE_MAX when there is none.
   *
   * @var size_t wrong_place.
   */
  size_t wrong_place;

  /**
   * The reason that is expected; empty for JSON_OK.
   *
   * @var const char *reason.
   */
  const char *reason;
};

/**
 * Check a call, and the same one without a place for the member and for the reason.
 *
 * @param const char *name
 *   What is checked, for the report.
 * @param const struct json *object
 *   The object, or another node, or NULL.
 * @param const char *const *names
 *   The names.
 * @param size_t name_count
 *   How many there are.
 * @param const struct object_case *expected
 *   What is expected.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_call(const char *name, const struct json *object, const char *const *names, size_t name_count, const struct object_case *expected) {
  struct json_error error = {.status = JSON_NO_MEMORY, .line = 7, .column = 7, .system_error = 7, .reason = "as before"};
  const struct json *wrong = object;
  enum json_status status = json_check_members(object, names, &wrong, name_count, &error);
  size_t failure_count = unit_test_report(name, "it has its status, and the error has the same", status == expected->status && error.status == status);
  failure_count += unit_test_report(name, "the error has no place, and no number of the system", error.line + error.column == 0 && error.system_error == 0);
  failure_count += unit_test_text(name, error.reason, expected->reason);

  const struct json *expected_wrong = NULL;
  if (expected->wrong_place != SIZE_MAX) {
    expected_wrong = json_first_child(object);
  }
  for (size_t i = 0; i < expected->wrong_place && expected_wrong != NULL; i++) {
    expected_wrong = json_next(expected_wrong);
  }
  failure_count += unit_test_report(name, "it gives the wrong member, or NULL", wrong == expected_wrong);
  status = json_check_members(object, names, NULL, name_count, NULL);
  return failure_count + unit_test_report(name, "the status is the same for a caller who wants nothing else", status == expected->status);
}

/**
 * Check objects with known, unknown and double members.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_objects(void) {
  const struct object_case cases[] = {
    {"{}", JSON_OK, SIZE_MAX, ""},
    {"{\"port\":1}", JSON_OK, SIZE_MAX, ""},
    {"{\"\":1,\"path\":{\"other\":2},\"port\":[3]}", JSON_OK, SIZE_MAX, ""},
    {"{\"prot\":1}", JSON_MEMBER_UNKNOWN, 0, "the member \"prot\" is unknown"},
    {"{\"port\":1,\"por\":1,\"ports\":1}", JSON_MEMBER_UNKNOWN, 1, "the member \"por\" is unknown"},
    {"{\"port\":1,\"path\":1,\"Port\":1}", JSON_MEMBER_UNKNOWN, 2, "the member \"Port\" is unknown"},
    {"{\"port\":1,\"path\":2,\"port\":1}", JSON_MEMBER_TWICE, 2, "the member \"port\" is there twice"},
    {"{\"\":1,\"\":1}", JSON_MEMBER_TWICE, 1, "the member \"\" is there twice"},
    {"{\"port\":1,\"port\":2,\"x\":3}", JSON_MEMBER_TWICE, 1, "the member \"port\" is there twice"},
    {"{\"port\":1,\"x\":2,\"port\":3}", JSON_MEMBER_UNKNOWN, 1, "the member \"x\" is unknown"},
    {"{\"x\":1,\"x\":2}", JSON_MEMBER_UNKNOWN, 0, "the member \"x\" is unknown"},
    {"[1]", JSON_WRONG_TYPE, SIZE_MAX, "the value isn't an object"},
    {"1", JSON_WRONG_TYPE, SIZE_MAX, "the value isn't an object"},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct json *tree = json_decode(cases[i].document, NULL);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "json_check_members() of %s", cases[i].document);
    failure_count += check_call(name, tree, known_names, KNOWN_COUNT, &cases[i]);
    json_destroy(&tree);
  }
  return failure_count;
}

/**
 * Check lists that are missing or empty, no object, and a member that is no object.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_arguments(void) {
  struct json *tree = json_decode("{\"port\":1}", NULL);
  const struct object_case no_object = {"", JSON_BAD_ARGUMENT, SIZE_MAX, "there is no object"};
  size_t failure_count = check_call("no object", NULL, known_names, KNOWN_COUNT, &no_object);
  const struct object_case no_list = {"", JSON_BAD_ARGUMENT, SIZE_MAX, "there is no list of names"};
  failure_count += check_call("no list", tree, NULL, 1, &no_list);
  const char *const names[] = {"port", NULL};
  const struct object_case no_name = {"", JSON_BAD_ARGUMENT, SIZE_MAX, "a name in the list is missing"};
  failure_count += check_call("a list without its last name", tree, names, 2, &no_name);
  const struct object_case right = {"", JSON_OK, SIZE_MAX, ""};
  failure_count += check_call("the same list without its end", tree, names, 1, &right);
  const struct object_case unknown = {"", JSON_MEMBER_UNKNOWN, 0, "the member \"port\" is unknown"};
  failure_count += check_call("a list of no names", tree, NULL, 0, &unknown);
  const struct json *port = json_find(tree, "port");
  const struct object_case wrong_type = {"", JSON_WRONG_TYPE, SIZE_MAX, "the member \"port\" isn't an object"};
  failure_count += check_call("a member that is no object", port, known_names, KNOWN_COUNT, &wrong_type);
  json_destroy(&tree);
  tree = json_object();
  failure_count += check_call("no names for an object without members", tree, NULL, 0, &right);
  json_destroy(&tree);
  return failure_count;
}

/**
 * Check numbers of names that no list can have, and the largest one that it can: the list ends at
 * once there, at a name that is missing.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_impossible_counts(void) {
  struct json *tree = json_decode("{\"port\":1}", NULL);
  const struct object_case too_many = {"", JSON_BAD_ARGUMENT, SIZE_MAX, "the number of names is above what a list can have"};
  size_t failure_count = check_call("a number of names that went below 0", tree, known_names, (size_t)(3 - 4), &too_many);
  failure_count += check_call("one name more than a list can have", tree, known_names, MOST_NAMES + 1, &too_many);
  const char *const no_names[] = {NULL};
  const struct object_case no_name = {"", JSON_BAD_ARGUMENT, SIZE_MAX, "a name in the list is missing"};
  failure_count += check_call("the most names that a list can have", tree, no_names, MOST_NAMES, &no_name);
  json_destroy(&tree);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_json_check_members_unit_tests(void) {
  size_t failure_count = check_objects();
  failure_count += check_arguments();
  failure_count += check_impossible_counts();
  return failure_count;
}
