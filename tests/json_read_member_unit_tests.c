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
 * @file json_read_member_unit_tests.c
 * @brief The tests of the functions that read a member with its limits.
 */

#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include "json_read_member_unit_tests.h"
#include "tree_checks.h"

/**
 * The object that every member is read from.
 */
static const char document[] = "{\"port\":8080,\"rate\":0.5,\"half\":2.5,\"three\":3.0,\"zero\":0,\"negative\":-1,\"big\":1e300,\"largest int\":2147483647,\"above int\":2147483648,\"least int\":-2147483648,\"below int\":-2147483649,\"largest size\":9007199254740991,\"above size\":9007199254740992,\"name\":\"abc\",\"letter\":\"\xc3\xa9\",\"empty\":\"\",\"yes\":true,\"no\":false,\"none\":null,\"list\":[1,2],\"no list\":[],\"object\":{\"a\":1},\"no object\":{},\"twice\":1,\"twice\":2}";

/**
 * How many functions read a member.
 */
#define CALL_COUNT 7

/**
 * What a call gave.
 */
struct outcome {

  /**
   * The status.
   *
   * @var enum json_status status.
   */
  enum json_status status;

  /**
   * What it wrote down.
   *
   * @var struct json_error error.
   */
  struct json_error error;
};

/**
 * Prepare an outcome whose error has something of an earlier refusal.
 *
 * @return struct outcome
 *   The outcome.
 */
static struct outcome prepare_outcome(void) {
  struct outcome outcome = {.status = JSON_NO_MEMORY, .error = {.status = JSON_NO_MEMORY, .line = 7, .column = 7, .system_error = 7, .reason = "as before"}};
  return outcome;
}

/**
 * Check the status and the reason of a call.
 *
 * @param const char *name
 *   The call, for the report.
 * @param const struct outcome *outcome
 *   What it gave.
 * @param enum json_status status
 *   The status that is expected.
 * @param const char *reason
 *   The reason that is expected; empty for JSON_OK.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_outcome(const char *name, const struct outcome *outcome, enum json_status status, const char *reason) {
  const struct json_error *error = &outcome->error;
  bool is_right = (outcome->status == status && error->status == status);
  size_t failure_count = unit_test_report(name, "it has its status, and the error has the same", is_right);
  failure_count += unit_test_report(name, "the error has no place, and no number of the system", error->line + error->column == 0 && error->system_error == 0);
  return failure_count + unit_test_text(name, error->reason, reason);
}

/**
 * A number that is read as a double.
 */
struct double_case {

  /**
   * The name of the member.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The least value of the call.
   *
   * @var double minimum.
   */
  double minimum;

  /**
   * The largest value of the call.
   *
   * @var double maximum.
   */
  double maximum;

  /**
   * The status that is expected.
   *
   * @var enum json_status status.
   */
  enum json_status status;

  /**
   * The number that is expected with JSON_OK. After a refusal, it has to be NaN.
   *
   * @var double value.
   */
  double value;

  /**
   * The reason that is expected.
   *
   * @var const char *reason.
   */
  const char *reason;
};

/**
 * Check json_read_double(), with and without a place for the reason.
 *
 * @param const struct json *object
 *   The object.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_doubles(const struct json *object) {
  const struct double_case cases[] = {
    {"rate", 0.0, 1.0, JSON_OK, 0.5, ""},
    {"rate", 0.5, 0.5, JSON_OK, 0.5, ""},
    {"big", -INFINITY, INFINITY, JSON_OK, 1e300, ""},
    {"twice", -INFINITY, INFINITY, JSON_OK, 1.0, ""},
    {"rate", 0.6, 1.0, JSON_TOO_SMALL, 0.0, "the member \"rate\" is below 0.6"},
    {"rate", -1.0, 0.1, JSON_TOO_LARGE, 0.0, "the member \"rate\" is above 0.1"},
    {"missing", 0.0, 1.0, JSON_MEMBER_MISSING, 0.0, "the member \"missing\" is missing"},
    {"name", 0.0, 1.0, JSON_WRONG_TYPE, 0.0, "the member \"name\" isn't a number"},
    {"yes", 0.0, 1.0, JSON_WRONG_TYPE, 0.0, "the member \"yes\" isn't a number"},
    {"none", 0.0, 1.0, JSON_WRONG_TYPE, 0.0, "the member \"none\" isn't a number"},
    {"rate", 1.0, 0.0, JSON_BAD_ARGUMENT, 0.0, "the least value is above the largest one, or a limit is NaN"},
    {"missing", NAN, 1.0, JSON_BAD_ARGUMENT, 0.0, "the least value is above the largest one, or a limit is NaN"},
    {"rate", 0.0, NAN, JSON_BAD_ARGUMENT, 0.0, "the least value is above the largest one, or a limit is NaN"},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    const struct double_case *test = &cases[i];
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "json_read_double() of \"%s\" from %g to %g", test->name, test->minimum, test->maximum);
    struct outcome outcome = prepare_outcome();
    double value = 7.5;
    outcome.status = json_read_double(object, test->name, test->minimum, test->maximum, &value, &outcome.error);
    failure_count += check_outcome(name, &outcome, test->status, test->reason);
    double same_value = 7.5;
    enum json_status status = json_read_double(object, test->name, test->minimum, test->maximum, &same_value, NULL);
    bool is_right = (test->status == JSON_OK) ? value == test->value && same_value == test->value : isnan(value) && isnan(same_value);
    failure_count += unit_test_report(name, "the value is right, also without a place for the reason", is_right && status == test->status);
  }
  return failure_count;
}

/**
 * A number that is read as an int.
 */
struct int_case {

  /**
   * The name of the member.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The least value of the call.
   *
   * @var int minimum.
   */
  int minimum;

  /**
   * The largest value of the call.
   *
   * @var int maximum.
   */
  int maximum;

  /**
   * The status that is expected.
   *
   * @var enum json_status status.
   */
  enum json_status status;

  /**
   * The number that is expected.
   *
   * @var int value.
   */
  int value;

  /**
   * The reason that is expected.
   *
   * @var const char *reason.
   */
  const char *reason;
};

/**
 * Check json_read_int(), with and without a place for the reason.
 *
 * @param const struct json *object
 *   The object.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_ints(const struct json *object) {
  const struct int_case cases[] = {
    {"port", 1, 65535, JSON_OK, 8080, ""},
    {"port", 8080, 8080, JSON_OK, 8080, ""},
    {"three", INT_MIN, INT_MAX, JSON_OK, 3, ""},
    {"largest int", INT_MIN, INT_MAX, JSON_OK, INT_MAX, ""},
    {"least int", INT_MIN, INT_MAX, JSON_OK, INT_MIN, ""},
    {"port", 8081, 65535, JSON_TOO_SMALL, INT_MIN, "the member \"port\" is below 8081"},
    {"port", 1, 8079, JSON_TOO_LARGE, INT_MIN, "the member \"port\" is above 8079"},
    {"above int", INT_MIN, INT_MAX, JSON_TOO_LARGE, INT_MIN, "the member \"above int\" is above 2147483647"},
    {"below int", INT_MIN, INT_MAX, JSON_TOO_SMALL, INT_MIN, "the member \"below int\" is below -2147483648"},
    {"half", 10, 20, JSON_NOT_WHOLE, INT_MIN, "the member \"half\" isn't a whole number"},
    {"missing", 1, 2, JSON_MEMBER_MISSING, INT_MIN, "the member \"missing\" is missing"},
    {"list", 1, 2, JSON_WRONG_TYPE, INT_MIN, "the member \"list\" isn't a number"},
    {"port", 2, 1, JSON_BAD_ARGUMENT, INT_MIN, "the least value is above the largest one, or a limit is NaN"},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    const struct int_case *test = &cases[i];
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "json_read_int() of \"%s\" from %d to %d", test->name, test->minimum, test->maximum);
    struct outcome outcome = prepare_outcome();
    int value = 7;
    outcome.status = json_read_int(object, test->name, test->minimum, test->maximum, &value, &outcome.error);
    failure_count += check_outcome(name, &outcome, test->status, test->reason);
    int same_value = 7;
    enum json_status status = json_read_int(object, test->name, test->minimum, test->maximum, &same_value, NULL);
    bool is_right = (value == test->value && same_value == test->value);
    failure_count += unit_test_report(name, "the value is right, also without a place for the reason", is_right && status == test->status);
  }
  return failure_count;
}

/**
 * A number that is read as a size, or a text whose length has two limits.
 */
struct size_case {

  /**
   * The name of the member.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The least value, or the least length.
   *
   * @var size_t minimum.
   */
  size_t minimum;

  /**
   * The largest value, or the greatest length.
   *
   * @var size_t maximum.
   */
  size_t maximum;

  /**
   * The status that is expected.
   *
   * @var enum json_status status.
   */
  enum json_status status;

  /**
   * The size that is expected. A text has none.
   *
   * @var size_t value.
   */
  size_t value;

  /**
   * The reason that is expected.
   *
   * @var const char *reason.
   */
  const char *reason;
};

/**
 * Check json_read_size(), with and without a place for the reason.
 *
 * @param const struct json *object
 *   The object.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_sizes(const struct json *object) {
  const struct size_case cases[] = {
    {"port", 1, SIZE_MAX, JSON_OK, 8080, ""},
    {"port", 8080, 8080, JSON_OK, 8080, ""},
    {"zero", 0, 0, JSON_OK, 0, ""},
    {"largest size", 0, SIZE_MAX, JSON_OK, 9007199254740991, ""},
    {"zero", 1, SIZE_MAX, JSON_TOO_SMALL, SIZE_MAX, "the member \"zero\" is below 1"},
    {"negative", 0, SIZE_MAX, JSON_TOO_SMALL, SIZE_MAX, "the member \"negative\" is below 0"},
    {"port", 1, 100, JSON_TOO_LARGE, SIZE_MAX, "the member \"port\" is above 100"},
    {"above size", 0, SIZE_MAX, JSON_TOO_LARGE, SIZE_MAX, "the member \"above size\" is above 9007199254740991"},
    {"half", 0, SIZE_MAX, JSON_NOT_WHOLE, SIZE_MAX, "the member \"half\" isn't a whole number"},
    {"missing", 0, SIZE_MAX, JSON_MEMBER_MISSING, SIZE_MAX, "the member \"missing\" is missing"},
    {"object", 0, SIZE_MAX, JSON_WRONG_TYPE, SIZE_MAX, "the member \"object\" isn't a number"},
    {"port", 2, 1, JSON_BAD_ARGUMENT, SIZE_MAX, "the least value is above the largest one"},
    {"port", SIZE_MAX, SIZE_MAX - 1, JSON_BAD_ARGUMENT, SIZE_MAX, "the least value is above the largest one"},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    const struct size_case *test = &cases[i];
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "json_read_size() of \"%s\" from %zu to %zu", test->name, test->minimum, test->maximum);
    struct outcome outcome = prepare_outcome();
    size_t value = 7;
    outcome.status = json_read_size(object, test->name, test->minimum, test->maximum, &value, &outcome.error);
    failure_count += check_outcome(name, &outcome, test->status, test->reason);
    size_t same_value = 7;
    enum json_status status = json_read_size(object, test->name, test->minimum, test->maximum, &same_value, NULL);
    bool is_right = (value == test->value && same_value == test->value);
    failure_count += unit_test_report(name, "the value is right, also without a place for the reason", is_right && status == test->status);
  }
  return failure_count;
}

/**
 * Check json_read_text(), with and without a place for the reason.
 *
 * @param const struct json *object
 *   The object.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_texts(const struct json *object) {
  const char wrong_lengths[] = "the least length is above the greatest one, or the greatest one is 0";
  const struct size_case cases[] = {
    {"name", 0, JSON_NO_LIMIT, JSON_OK, 0, ""},
    {"name", 3, 3, JSON_OK, 0, ""},
    {"letter", 2, 2, JSON_OK, 0, ""},
    {"empty", 0, 1, JSON_OK, 0, ""},
    {"empty", 1, JSON_NO_LIMIT, JSON_TOO_SMALL, 0, "the member \"empty\" is empty"},
    {"name", 4, 9, JSON_TOO_SMALL, 0, "the member \"name\" is shorter than 4 bytes"},
    {"name", 0, 2, JSON_TOO_LARGE, 0, "the member \"name\" is longer than 2 bytes"},
    {"letter", 0, 1, JSON_TOO_LARGE, 0, "the member \"letter\" is longer than 1 byte"},
    {"missing", 0, 1, JSON_MEMBER_MISSING, 0, "the member \"missing\" is missing"},
    {"port", 0, 1, JSON_WRONG_TYPE, 0, "the member \"port\" isn't a text"},
    {"name", 0, 0, JSON_BAD_ARGUMENT, 0, wrong_lengths},
    {"name", 4, 3, JSON_BAD_ARGUMENT, 0, wrong_lengths},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    const struct size_case *test = &cases[i];
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "json_read_text() of \"%s\" from %zu to %zu bytes", test->name, test->minimum, test->maximum);
    struct outcome outcome = prepare_outcome();
    const char *text = "as before";
    outcome.status = json_read_text(object, test->name, test->minimum, test->maximum, &text, &outcome.error);
    failure_count += check_outcome(name, &outcome, test->status, test->reason);
    const char *same_text = "as before";
    enum json_status status = json_read_text(object, test->name, test->minimum, test->maximum, &same_text, NULL);
    const struct json *member = (test->status == JSON_OK) ? json_find(object, test->name) : NULL;
    const char *expected = json_node_to_text(member);
    failure_count += unit_test_report(name, "the text is that of the tree, also without a place for the reason", text == expected && same_text == expected && status == test->status);
  }
  return failure_count;
}

/**
 * Say what a call for one type has to give for a member.
 *
 * @param const struct json *member
 *   The member, or NULL when it is missing.
 * @param const char *name
 *   Its name.
 * @param enum json_type type
 *   The type that the call reads.
 * @param const char *type_reason
 *   What follows the name in the reason when the member has another type.
 *
 * @return struct outcome
 *   The status and the reason.
 */
static struct outcome expect_outcome(const struct json *member, const char *name, enum json_type type, const char *type_reason) {
  struct outcome expected = {.status = JSON_OK, .error = {.status = JSON_OK}};
  if (json_type(member) != type) {
    expected.status = (member == NULL) ? JSON_MEMBER_MISSING : JSON_WRONG_TYPE;
    (void)snprintf(expected.error.reason, sizeof(expected.error.reason), "the member \"%s\" %s", name, (member == NULL) ? "is missing" : type_reason); // It fits.
  }
  return expected;
}

/**
 * Check json_read_bool(), json_read_array() and json_read_object(), which have no limits, for one
 * member.
 *
 * @param const struct json *object
 *   The object.
 * @param const char *member_name
 *   The name of the member.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_types_of_member(const struct json *object, const char *member_name) {
  const struct json *member = json_find(object, member_name);
  struct outcome expected = expect_outcome(member, member_name, JSON_BOOLEAN, "isn't true or false");
  struct outcome outcome = prepare_outcome();
  bool value = true;
  outcome.status = json_read_bool(object, member_name, &value, &outcome.error);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "json_read_bool() of \"%s\"", member_name);
  size_t failure_count = check_outcome(name, &outcome, expected.status, expected.error.reason);
  bool is_true = (strcmp(member_name, "yes") == 0);
  failure_count += unit_test_report(name, "only the right member is true", value == is_true);

  expected = expect_outcome(member, member_name, JSON_ARRAY, "isn't an array");
  outcome = prepare_outcome();
  const struct json *found = object;
  outcome.status = json_read_array(object, member_name, &found, &outcome.error);
  (void)snprintf(name, sizeof(name), "json_read_array() of \"%s\"", member_name);
  failure_count += check_outcome(name, &outcome, expected.status, expected.error.reason);
  failure_count += unit_test_report(name, "it gives the array of the tree, or NULL", found == ((expected.status == JSON_OK) ? member : NULL));

  expected = expect_outcome(member, member_name, JSON_OBJECT, "isn't an object");
  outcome = prepare_outcome();
  found = object;
  outcome.status = json_read_object(object, member_name, &found, &outcome.error);
  (void)snprintf(name, sizeof(name), "json_read_object() of \"%s\"", member_name);
  failure_count += check_outcome(name, &outcome, expected.status, expected.error.reason);
  failure_count += unit_test_report(name, "it gives the object of the tree, or NULL", found == ((expected.status == JSON_OK) ? member : NULL));
  return failure_count;
}

/**
 * Check the three calls without limits for members of each type.
 *
 * @param const struct json *object
 *   The object.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_types(const struct json *object) {
  const char *const names[] = {"yes", "no", "list", "no list", "object", "no object", "port", "none", "missing"};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(names) / sizeof(names[0]); i++) {
    failure_count += check_types_of_member(object, names[i]);
  }
  return failure_count;
}

/**
 * Read a member of a node with each of the seven calls, and check that all of them refuse it for
 * the same reason.
 *
 * @param const char *subject
 *   What is wrong, for the report.
 * @param const struct json *object
 *   The node.
 * @param const char *name
 *   The name of the member.
 * @param enum json_status status
 *   The status that is expected.
 * @param const char *reason
 *   The reason that is expected.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_by_all(const char *subject, const struct json *object, const char *name, enum json_status status, const char *reason) {
  struct outcome outcomes[CALL_COUNT];
  for (size_t i = 0; i < CALL_COUNT; i++) {
    outcomes[i] = prepare_outcome();
  }
  double number = 7.5;
  int whole_number = 7;
  size_t size = 7;
  const char *text = "as before";
  bool is_true = true;
  const struct json *array = object;
  const struct json *inner_object = object;
  outcomes[0].status = json_read_double(object, name, 0.0, 1.0, &number, &outcomes[0].error);
  outcomes[1].status = json_read_int(object, name, 0, 1, &whole_number, &outcomes[1].error);
  outcomes[2].status = json_read_size(object, name, 0, 1, &size, &outcomes[2].error);
  outcomes[3].status = json_read_text(object, name, 0, 1, &text, &outcomes[3].error);
  outcomes[4].status = json_read_bool(object, name, &is_true, &outcomes[4].error);
  outcomes[5].status = json_read_array(object, name, &array, &outcomes[5].error);
  outcomes[6].status = json_read_object(object, name, &inner_object, &outcomes[6].error);

  size_t failure_count = 0;
  for (size_t i = 0; i < CALL_COUNT; i++) {
    char call[NAME_SIZE];
    (void)snprintf(call, sizeof(call), "%s, read in way %zu", subject, i + 1);
    failure_count += check_outcome(call, &outcomes[i], status, reason);
  }
  bool has_no_number = isnan(number) && whole_number == INT_MIN && size == SIZE_MAX;
  failure_count += unit_test_report(subject, "no call leaves a number that looks like a result", has_no_number);
  failure_count += unit_test_report(subject, "no call leaves a text or true", text == NULL && !is_true);
  return failure_count + unit_test_report(subject, "no call leaves an array or an object", array == NULL && inner_object == NULL);
}

/**
 * Check calls without an object, a name or a place for the value, and a node that is no object.
 *
 * @param const struct json *object
 *   The object.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_wrong_calls(const struct json *object) {
  size_t failure_count = check_refused_by_all("no object", NULL, "port", JSON_BAD_ARGUMENT, "there is no object");
  failure_count += check_refused_by_all("no name", object, NULL, JSON_BAD_ARGUMENT, "there is no name");
  const struct json *list = json_find(object, "list");
  failure_count += check_refused_by_all("a member of an array with a name", list, "port", JSON_WRONG_TYPE, "the member \"list\" isn't an object");
  const struct json *element = json_first_child(list);
  failure_count += check_refused_by_all("a member of a number without a name", element, "port", JSON_WRONG_TYPE, "the value isn't an object");

  struct outcome outcomes[CALL_COUNT];
  for (size_t i = 0; i < CALL_COUNT; i++) {
    outcomes[i] = prepare_outcome();
  }
  outcomes[0].status = json_read_double(object, "rate", 0.0, 1.0, NULL, &outcomes[0].error);
  outcomes[1].status = json_read_int(object, "port", 1, 65535, NULL, &outcomes[1].error);
  outcomes[2].status = json_read_size(object, "port", 1, 65535, NULL, &outcomes[2].error);
  outcomes[3].status = json_read_text(object, "name", 0, 9, NULL, &outcomes[3].error);
  outcomes[4].status = json_read_bool(object, "yes", NULL, &outcomes[4].error);
  outcomes[5].status = json_read_array(object, "list", NULL, &outcomes[5].error);
  outcomes[6].status = json_read_object(object, "object", NULL, &outcomes[6].error);
  for (size_t i = 0; i < CALL_COUNT; i++) {
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "no place for the value, read in way %zu", i + 1);
    failure_count += check_outcome(name, &outcomes[i], JSON_BAD_ARGUMENT, "there is no place for the value");
  }
  enum json_status status = json_read_size(object, "port", 2, 1, NULL, NULL);
  return failure_count + unit_test_report("json_read_size()", "limits in the wrong order and no place for the value", status == JSON_BAD_ARGUMENT);
}

/**
 * Check numbers that aren't finite. Only a tree that a program built can have them.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_not_finite(void) {
  struct json *object = json_object();
  json_add_double(object, "nan", NAN);
  json_add_double(object, "inf", INFINITY);
  struct outcome outcome = prepare_outcome();
  double number = 7.5;
  outcome.status = json_read_double(object, "nan", -INFINITY, INFINITY, &number, &outcome.error);
  size_t failure_count = check_outcome("json_read_double() of NaN", &outcome, JSON_NOT_FINITE, "the member \"nan\" has a number that isn't finite");
  outcome.status = json_read_double(object, "inf", 0.0, 1.0, &number, &outcome.error);
  failure_count += check_outcome("json_read_double() of an infinity", &outcome, JSON_TOO_LARGE, "the member \"inf\" is above 1");
  outcome.status = json_read_double(object, "inf", 0.0, INFINITY, &number, &outcome.error);
  failure_count += check_outcome("json_read_double() of an infinity without a limit", &outcome, JSON_OK, "");
  bool is_infinite = isinf(number);
  failure_count += unit_test_report("json_read_double()", "an infinity without a limit is read", is_infinite);
  int whole_number = 7;
  outcome.status = json_read_int(object, "nan", INT_MIN, INT_MAX, &whole_number, &outcome.error);
  failure_count += check_outcome("json_read_int() of NaN", &outcome, JSON_NOT_WHOLE, "the member \"nan\" isn't a whole number");
  outcome.status = json_read_int(object, "inf", INT_MIN, INT_MAX, &whole_number, &outcome.error);
  failure_count += check_outcome("json_read_int() of an infinity", &outcome, JSON_TOO_LARGE, "the member \"inf\" is above 2147483647");
  json_destroy(&object);
  return failure_count;
}

/**
 * Check how a name is shown in a reason, and that the longest reason fits.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_shown_names(void) {
  struct json *object = json_object();
  struct outcome outcome = prepare_outcome();
  int value = 7;
  outcome.status = json_read_int(object, "a\tb", 0, 1, &value, &outcome.error);
  size_t failure_count = check_outcome("a name with a control character", &outcome, JSON_MEMBER_MISSING, "the member \"a b\" is missing");

  char name[200];
  memset(name, 'n', sizeof(name) - 1);
  name[sizeof(name) - 1] = '\0';
  json_add_double(object, name, -1.0);
  double number = 7.5;
  outcome.status = json_read_double(object, name, -1.2345678901234568e-300, 0.0, &number, &outcome.error);
  char expected[JSON_REASON_SIZE];
  (void)snprintf(expected, sizeof(expected), "the member \"%.79s\" is below -1.2345678901234568e-300", name); // It fits.
  failure_count += check_outcome("a long name and a long limit", &outcome, JSON_TOO_SMALL, expected);
  json_destroy(&object);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_json_read_member_unit_tests(void) {
  struct json *object = json_decode(document, NULL);
  size_t failure_count = check_doubles(object);
  failure_count += check_ints(object);
  failure_count += check_sizes(object);
  failure_count += check_texts(object);
  failure_count += check_types(object);
  failure_count += check_wrong_calls(object);
  failure_count += check_not_finite();
  failure_count += check_shown_names();
  json_destroy(&object);
  return failure_count;
}
