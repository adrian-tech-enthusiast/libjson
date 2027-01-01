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
 * @file json_read_list_unit_tests.c
 * @brief The tests of the functions that read a list of numbers.
 */

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/json_members.h"
#include "../include/json_text.h"
#include "../include/json_tree.h"
#include "json_read_list_unit_tests.h"
#include "outcome_checks.h"

/**
 * The elements that each call asks for.
 */
#define COUNT 3

/**
 * The places of the program: one more, which no call may write.
 */
#define PLACE_COUNT (COUNT + 1)

/**
 * The room for the name of a check.
 */
#define NAME_SIZE 128

/**
 * The object that the lists are read from.
 */
static const char document[] = "{\"right\":[0.1,-0.3,320.2519111111193],\"whole\":[0,9007199254740991,3.0],\"two\":[1,2],\"four\":[1,2,3,4],\"one\":[1],\"none\":[],\"null first\":[null,2,3],\"text last\":[1,2,\"3\"],\"list last\":[1,2,[3]],\"half last\":[1,2,2.5],\"below last\":[1,2,-1],\"above last\":[1,2,9007199254740992],\"half first\":[0.5,2,3],\"number\":7,\"text\":\"1,2,3\",\"object\":{\"a\":1,\"b\":2,\"c\":3}}";

/**
 * What stands in the places of the program before each call.
 */
static const double old_numbers[PLACE_COUNT] = {7.25, -0.0, 1e300, 0.7};
static const size_t old_sizes[PLACE_COUNT] = {77, SIZE_MAX, 0, 5};

/**
 * A list that is refused.
 */
struct list_case {

  /**
   * The name of the member.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The status that is expected.
   *
   * @var enum json_status status.
   */
  enum json_status status;

  /**
   * The reason that is expected.
   *
   * @var const char *reason.
   */
  const char *reason;
};

/**
 * What both functions refuse.
 */
static const struct list_case shared_cases[] = {
  {"missing", JSON_MEMBER_MISSING, "the member \"missing\" is missing"},
  {"number", JSON_WRONG_TYPE, "the member \"number\" isn't an array"},
  {"text", JSON_WRONG_TYPE, "the member \"text\" isn't an array"},
  {"object", JSON_WRONG_TYPE, "the member \"object\" isn't an array"},
  {"none", JSON_TOO_SMALL, "the member \"none\" has 0 elements, not 3"},
  {"one", JSON_TOO_SMALL, "the member \"one\" has 1 element, not 3"},
  {"two", JSON_TOO_SMALL, "the member \"two\" has 2 elements, not 3"},
  {"four", JSON_TOO_LARGE, "the member \"four\" has 4 elements, not 3"},
  {"null first", JSON_WRONG_TYPE, "element 1 of the member \"null first\" isn't a number"},
  {"text last", JSON_WRONG_TYPE, "element 3 of the member \"text last\" isn't a number"},
  {"list last", JSON_WRONG_TYPE, "element 3 of the member \"list last\" isn't a number"},
};

/**
 * What only json_read_sizes() refuses.
 */
static const struct list_case size_cases[] = {
  {"half first", JSON_NOT_WHOLE, "element 1 of the member \"half first\" isn't a whole number"},
  {"half last", JSON_NOT_WHOLE, "element 3 of the member \"half last\" isn't a whole number"},
  {"below last", JSON_TOO_SMALL, "element 3 of the member \"below last\" is below 0"},
  {"above last", JSON_TOO_LARGE, "element 3 of the member \"above last\" is above 9007199254740991"},
};

/**
 * Read a list as numbers, and check the answer and the places of the program.
 *
 * @param const struct json *object
 *   The object.
 * @param const struct list_case *test
 *   The member, and what has to come of it.
 * @param const double *expected
 *   The COUNT numbers that are expected, or NULL when the list is refused.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_numbers(const struct json *object, const struct list_case *test, const double *expected) {
  double numbers[PLACE_COUNT];
  double expected_numbers[PLACE_COUNT];
  memcpy(numbers, old_numbers, sizeof(numbers));
  memcpy(expected_numbers, old_numbers, sizeof(expected_numbers));
  if (expected != NULL) {
    memcpy(expected_numbers, expected, COUNT * sizeof(double));
  }
  struct outcome outcome = prepare_outcome();
  outcome.status = json_read_numbers(object, test->name, numbers, COUNT, &outcome.error);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "json_read_numbers() of \"%s\"", test->name); // Each name fits, here and below.
  size_t failure_count = check_outcome(name, &outcome, test->status, test->reason);
  (void)snprintf(name, sizeof(name), "the numbers after json_read_numbers() of \"%s\"", test->name);
  return failure_count + unit_test_identical(name, numbers, expected_numbers, PLACE_COUNT);
}

/**
 * Read a list as sizes, and check the answer and the places of the program.
 *
 * @param const struct json *object
 *   The object.
 * @param const struct list_case *test
 *   The member, and what has to come of it.
 * @param const size_t *expected
 *   The COUNT sizes that are expected, or NULL when the list is refused.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_sizes(const struct json *object, const struct list_case *test, const size_t *expected) {
  size_t sizes[PLACE_COUNT];
  size_t expected_sizes[PLACE_COUNT];
  memcpy(sizes, old_sizes, sizeof(sizes));
  memcpy(expected_sizes, old_sizes, sizeof(expected_sizes));
  if (expected != NULL) {
    memcpy(expected_sizes, expected, COUNT * sizeof(size_t));
  }
  struct outcome outcome = prepare_outcome();
  outcome.status = json_read_sizes(object, test->name, sizes, COUNT, &outcome.error);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "json_read_sizes() of \"%s\"", test->name); // Each name fits, here and below.
  size_t failure_count = check_outcome(name, &outcome, test->status, test->reason);
  for (size_t i = 0; i < PLACE_COUNT; i++) {
    (void)snprintf(name, sizeof(name), "place %zu after json_read_sizes() of \"%s\"", i, test->name);
    failure_count += unit_test_size(name, sizes[i], expected_sizes[i]);
  }
  return failure_count;
}

/**
 * Read the lists of a text. Each of their elements has a node of its own.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_decoded_lists(void) {
  struct json *object = json_decode(document, NULL);
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(shared_cases) / sizeof(shared_cases[0]); i++) {
    failure_count += check_numbers(object, &shared_cases[i], NULL);
    failure_count += check_sizes(object, &shared_cases[i], NULL);
  }
  for (size_t i = 0; i < sizeof(size_cases) / sizeof(size_cases[0]); i++) {
    failure_count += check_sizes(object, &size_cases[i], NULL);
  }
  static const struct list_case right_case = {"right", JSON_OK, ""};
  static const double right_numbers[COUNT] = {0.1, -0.3, 320.2519111111193};
  failure_count += check_numbers(object, &right_case, right_numbers);
  static const struct list_case whole_case = {"whole", JSON_OK, ""};
  static const size_t whole_sizes[COUNT] = {0, 9007199254740991, 3};
  failure_count += check_sizes(object, &whole_case, whole_sizes);
  json_destroy(&object);
  return failure_count;
}

/**
 * Read the lists of a tree that was never a text. Each of them is one node with all its numbers.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_built_lists(void) {
  static const double right_numbers[COUNT] = {0.1, -0.3, 320.2519111111193};
  static const double whole_numbers[COUNT] = {2.0, 0.0, 9007199254740991.0};
  static const size_t whole_sizes[COUNT] = {2, 0, 9007199254740991};
  static const double nan_numbers[COUNT] = {1.0, 2.0, NAN};
  static const double infinite_numbers[COUNT] = {-INFINITY, 2.0, 3.0};
  static const double half_numbers[COUNT] = {1.0, 2.0, 2.5};
  static const double many_numbers[COUNT + 1] = {1.0, 2.0, 3.0, 4.0};
  struct json *object = json_object();
  json_add_numbers(object, "block", right_numbers, COUNT);
  json_add_numbers(object, "whole block", whole_numbers, COUNT);
  json_add_numbers(object, "NaN last", nan_numbers, COUNT);
  json_add_numbers(object, "infinity first", infinite_numbers, COUNT);
  json_add_numbers(object, "half block", half_numbers, COUNT);
  json_add_numbers(object, "short block", many_numbers, COUNT - 1);
  json_add_numbers(object, "long block", many_numbers, COUNT + 1);

  static const struct list_case numbers_cases[] = {
    {"NaN last", JSON_NOT_FINITE, "element 3 of the member \"NaN last\" has a number that isn't finite"},
    {"infinity first", JSON_NOT_FINITE, "element 1 of the member \"infinity first\" has a number that isn't finite"},
    {"short block", JSON_TOO_SMALL, "the member \"short block\" has 2 elements, not 3"},
    {"long block", JSON_TOO_LARGE, "the member \"long block\" has 4 elements, not 3"},
  };
  static const struct list_case sizes_cases[] = {
    {"NaN last", JSON_NOT_WHOLE, "element 3 of the member \"NaN last\" isn't a whole number"},
    {"infinity first", JSON_TOO_SMALL, "element 1 of the member \"infinity first\" is below 0"},
    {"half block", JSON_NOT_WHOLE, "element 3 of the member \"half block\" isn't a whole number"},
    {"short block", JSON_TOO_SMALL, "the member \"short block\" has 2 elements, not 3"},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(numbers_cases) / sizeof(numbers_cases[0]); i++) {
    failure_count += check_numbers(object, &numbers_cases[i], NULL);
  }
  for (size_t i = 0; i < sizeof(sizes_cases) / sizeof(sizes_cases[0]); i++) {
    failure_count += check_sizes(object, &sizes_cases[i], NULL);
  }
  static const struct list_case right_case = {"block", JSON_OK, ""};
  failure_count += check_numbers(object, &right_case, right_numbers);
  static const struct list_case whole_case = {"whole block", JSON_OK, ""};
  failure_count += check_sizes(object, &whole_case, whole_sizes);
  json_destroy(&object);
  return failure_count;
}

/**
 * Check lists without elements, and calls without a place for them.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_empty_lists(void) {
  struct json *object = json_decode(document, NULL);
  struct outcome outcome = prepare_outcome();
  outcome.status = json_read_numbers(object, "none", NULL, 0, &outcome.error);
  size_t failure_count = check_outcome("json_read_numbers() of no element without a place", &outcome, JSON_OK, "");
  outcome = prepare_outcome();
  outcome.status = json_read_sizes(object, "none", NULL, 0, &outcome.error);
  failure_count += check_outcome("json_read_sizes() of no element without a place", &outcome, JSON_OK, "");
  outcome.status = json_read_numbers(object, "one", NULL, 0, &outcome.error);
  failure_count += check_outcome("json_read_numbers() of one element where none is asked for", &outcome, JSON_TOO_LARGE, "the member \"one\" has 1 element, not 0");
  outcome.status = json_read_sizes(object, "one", NULL, 0, &outcome.error);
  failure_count += check_outcome("json_read_sizes() of one element where none is asked for", &outcome, JSON_TOO_LARGE, "the member \"one\" has 1 element, not 0");
  outcome.status = json_read_numbers(object, "right", NULL, COUNT, &outcome.error);
  failure_count += check_outcome("json_read_numbers() without a place", &outcome, JSON_BAD_ARGUMENT, "there is no place for the value");
  outcome.status = json_read_sizes(object, "whole", NULL, COUNT, &outcome.error);
  failure_count += check_outcome("json_read_sizes() without a place", &outcome, JSON_BAD_ARGUMENT, "there is no place for the value");
  json_destroy(&object);
  return failure_count;
}

/**
 * Check calls without an object, without a name, without an error, and with a node that is no
 * object.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_wrong_calls(void) {
  struct json *list = json_decode("[1,2,3]", NULL);
  struct json *object = json_decode(document, NULL);
  double numbers[COUNT] = {0.0};
  size_t sizes[COUNT] = {0};
  struct outcome outcome = prepare_outcome();
  outcome.status = json_read_numbers(NULL, "right", numbers, COUNT, &outcome.error);
  size_t failure_count = check_outcome("json_read_numbers() without an object", &outcome, JSON_BAD_ARGUMENT, "there is no object");
  outcome.status = json_read_sizes(object, NULL, sizes, COUNT, &outcome.error);
  failure_count += check_outcome("json_read_sizes() without a name", &outcome, JSON_BAD_ARGUMENT, "there is no name");
  outcome.status = json_read_numbers(list, "right", numbers, COUNT, &outcome.error);
  failure_count += check_outcome("json_read_numbers() of an array", &outcome, JSON_WRONG_TYPE, "the value isn't an object");
  enum json_status status = json_read_numbers(object, "right", numbers, COUNT, NULL);
  failure_count += unit_test_report("json_read_numbers()", "reads a list without an error", status == JSON_OK);
  status = json_read_sizes(object, "right", sizes, COUNT, NULL);
  failure_count += unit_test_report("json_read_sizes()", "refuses a list without an error", status == JSON_NOT_WHOLE);
  json_destroy(&object);
  json_destroy(&list);
  return failure_count;
}

/**
 * Check that the longest reasons fit, and that a name is shown as in the other reasons.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_long_reasons(void) {
  char name[200];
  memset(name, 'n', sizeof(name) - 1);
  name[1] = '\t';
  name[sizeof(name) - 1] = '\0';
  const double wrong_numbers[COUNT] = {1.0, INFINITY, 3.0};
  struct json *object = json_object();
  json_add_numbers(object, name, wrong_numbers, COUNT);
  name[1] = ' ';
  char shown_name[80];
  (void)snprintf(shown_name, sizeof(shown_name), "%.79s", name); // Only so many bytes are shown.
  name[1] = '\t';
  double numbers[COUNT] = {0.0};
  char expected[JSON_REASON_SIZE];
  struct outcome outcome = prepare_outcome();
  outcome.status = json_read_numbers(object, name, numbers, COUNT, &outcome.error);
  (void)snprintf(expected, sizeof(expected), "element 2 of the member \"%s\" has a number that isn't finite", shown_name); // It fits, here and below.
  size_t failure_count = check_outcome("an element of a member with a long name", &outcome, JSON_NOT_FINITE, expected);
  outcome.status = json_read_numbers(object, name, numbers, SIZE_MAX, &outcome.error);
  (void)snprintf(expected, sizeof(expected), "the member \"%s\" has 3 elements, not %zu", shown_name, SIZE_MAX);
  failure_count += check_outcome("the largest count and a long name", &outcome, JSON_TOO_SMALL, expected);
  json_destroy(&object);
  return failure_count;
}

/**
 * Check that json_read_array() refuses a list that was never a text, says what reads it, and takes
 * the same list from its text.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_array_of_list(void) {
  static const double numbers[COUNT] = {1.0, 2.0, 3.0};
  struct json *object = json_object();
  json_add_numbers(object, "rates", numbers, COUNT);
  const struct json *array = object;
  struct outcome outcome = prepare_outcome();
  outcome.status = json_read_array(object, "rates", &array, &outcome.error);
  size_t failure_count = check_outcome("json_read_array() of a list in one node", &outcome, JSON_WRONG_TYPE, "the member \"rates\" is a list of numbers, which json_read_numbers() reads");
  failure_count += unit_test_report("json_read_array() of a list in one node", "it gives no array", array == NULL);
  const struct json *other_object = object;
  outcome.status = json_read_object(object, "rates", &other_object, &outcome.error);
  failure_count += check_outcome("json_read_object() of a list in one node", &outcome, JSON_WRONG_TYPE, "the member \"rates\" isn't an object");

  char *text = json_encode(object, NULL);
  struct json *read_object = json_decode(text, NULL);
  outcome.status = json_read_array(read_object, "rates", &array, &outcome.error);
  failure_count += check_outcome("json_read_array() of the same list from its text", &outcome, JSON_OK, "");
  size_t element_count = json_count(array);
  failure_count += unit_test_size("json_read_array() of the same list from its text: the elements", element_count, COUNT);
  allocator_free(text);
  json_destroy(&object);
  json_destroy(&read_object);
  return failure_count;
}

/**
 * Write numbers of very different sizes, and read them back from the text.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_written_list(void) {
  static const double numbers[COUNT] = {1.0 / 3.0, -4.9406564584124654e-324, 1.7976931348623157e308};
  struct json *object = json_object();
  json_add_numbers(object, "list", numbers, COUNT);
  char *text = json_encode(object, NULL);
  struct json *read_object = json_decode(text, NULL);
  double read_numbers[COUNT] = {0.0};
  enum json_status status = json_read_numbers(read_object, "list", read_numbers, COUNT, NULL);
  size_t failure_count = unit_test_report("a list that json_add_numbers() added", "is read from its text", status == JSON_OK);
  failure_count += unit_test_identical("a list that json_add_numbers() added", read_numbers, numbers, COUNT);
  allocator_free(text);
  json_destroy(&object);
  json_destroy(&read_object);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_json_read_list_unit_tests(void) {
  size_t failure_count = check_decoded_lists();
  failure_count += check_built_lists();
  failure_count += check_empty_lists();
  failure_count += check_wrong_calls();
  failure_count += check_long_reasons();
  failure_count += check_array_of_list();
  failure_count += check_written_list();
  return failure_count;
}
