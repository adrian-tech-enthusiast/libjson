#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/json.h"
#include "json_node_number_unit_tests.h"

/**
 * The value that stands in the caller's variable before each call. A refused
 * node must leave it there.
 */
#define UNTOUCHED 4711

/**
 * Prints the result of one check.
 *
 * @param const int is_right
 *   1 when the check passed, otherwise 0.
 * @param const char *description
 *   What was checked.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int report(const int is_right, const char *description) {
  if (is_right == 1) {
    printf("[Passed] %s\n", description);
    return 0;
  }
  printf("[Failed] %s\n", description);
  return 1;
}

/**
 * Reads right nodes, and gives no place for the result.
 *
 * @return int
 *   The number of failures.
 */
static int check_right_nodes(void) {
  struct json *number = json_number(-2.75);
  struct json *text = json_string("0.1");
  double double_value = UNTOUCHED;
  int int_value = UNTOUCHED;
  long double long_double_value = UNTOUCHED;
  int failure_count = 0;
  int status = json_node_to_double(number, &double_value);
  failure_count += report(status == 0 && double_value == -2.75, "json_node_to_double() reads a number");
  status = json_node_to_int(number, &int_value);
  failure_count += report(status == 0 && int_value == -2, "json_node_to_int() cuts the decimals off");
  status = json_node_to_long_double(text, &long_double_value);
  failure_count += report(status == 0 && long_double_value == 0.1L, "json_node_to_long_double() reads a number in a string");
  // Each call lacks only the place for the result.
  status = json_node_to_double(number, NULL);
  failure_count += report(status == 1, "json_node_to_double() refuses to write nowhere");
  status = json_node_to_int(number, NULL);
  failure_count += report(status == 1, "json_node_to_int() refuses to write nowhere");
  status = json_node_to_long_double(text, NULL);
  failure_count += report(status == 1, "json_node_to_long_double() refuses to write nowhere");
  json_destroy(number);
  json_destroy(text);
  return failure_count;
}

/**
 * Gives one wrong node to the three functions.
 *
 * @param const struct json *node
 *   The node, or NULL. No function can read a number from it.
 * @param const char *description
 *   What is wrong with it.
 *
 * @return int
 *   The number of failures.
 */
static int check_refused_node(const struct json *node, const char *description) {
  double double_value = UNTOUCHED;
  int int_value = UNTOUCHED;
  long double long_double_value = UNTOUCHED;
  printf("  %s:\n", description);
  int failure_count = 0;
  int status = json_node_to_double(node, &double_value);
  failure_count += report(status == 1 && double_value == UNTOUCHED, "json_node_to_double() refuses it");
  status = json_node_to_int(node, &int_value);
  failure_count += report(status == 1 && int_value == UNTOUCHED, "json_node_to_int() refuses it");
  status = json_node_to_long_double(node, &long_double_value);
  failure_count += report(status == 1 && long_double_value == UNTOUCHED, "json_node_to_long_double() refuses it");
  return failure_count;
}

/**
 * Gives the three functions no node, nodes of other types, and nodes without a
 * value.
 *
 * @return int
 *   The number of failures.
 */
static int check_wrong_nodes(void) {
  int failure_count = check_refused_node(NULL, "no node");
  struct json *boolean = json_bool(1);
  failure_count += check_refused_node(boolean, "a boolean");
  json_destroy(boolean);
  struct json *array = json_decode("[1]");
  failure_count += check_refused_node(array, "an array");
  json_destroy(array);
  struct json *number = json_create(JSON_NUMBER, NULL);
  failure_count += check_refused_node(number, "a number without a value");
  json_destroy(number);
  struct json *string = json_create(JSON_STRING, NULL);
  failure_count += check_refused_node(string, "a string without a value");
  json_destroy(string);
  return failure_count;
}

/**
 * Gives a number node to the function for strings, and strings to the others.
 *
 * @return int
 *   The number of failures.
 */
static int check_exchanged_types(void) {
  // The bytes of this number are the text "1234567" with its closing NUL, so only
  // the type of its node says that it is no string.
  double text_like_number = 0.0;
  memcpy(&text_like_number, "1234567", sizeof(text_like_number));
  struct json *number = json_number(text_like_number);
  struct json *text = json_string("1");
  struct json *words = json_string("1 or 2");
  double double_value = UNTOUCHED;
  long double long_double_value = UNTOUCHED;
  int failure_count = 0;
  int status = json_node_to_double(text, &double_value);
  failure_count += report(status == 1 && double_value == UNTOUCHED, "json_node_to_double() refuses a string");
  status = json_node_to_long_double(number, &long_double_value);
  failure_count += report(status == 1 && long_double_value == UNTOUCHED, "json_node_to_long_double() refuses a number");
  status = json_node_to_long_double(words, &long_double_value);
  failure_count += report(status == 1 && long_double_value == UNTOUCHED, "json_node_to_long_double() refuses a string that isn't one number");
  json_destroy(number);
  json_destroy(text);
  json_destroy(words);
  return failure_count;
}

/**
 * Converts the numbers around both ends of an int.
 *
 * @return int
 *   The number of failures.
 */
static int check_int_limits(void) {
  const double numbers[] = {2147483647.0, 2147483647.5, 2147483648.0, -2147483648.0, -2147483648.5, -2147483649.0, 1e10, -1e300, NAN, INFINITY, -INFINITY};
  const int statuses[] = {0, 0, 1, 0, 0, 1, 1, 1, 1, 1, 1};
  const int values[] = {INT_MAX, INT_MAX, 0, INT_MIN, INT_MIN, 0, 0, 0, 0, 0, 0};
  const size_t number_count = sizeof(numbers) / sizeof(numbers[0]);
  int failure_count = 0;
  for (size_t i = 0; i < number_count; i++) {
    struct json *node = json_number(numbers[i]);
    int value = UNTOUCHED;
    const int status = json_node_to_int(node, &value);
    json_destroy(node);
    const int expected_value = (statuses[i] == 0) ? values[i] : UNTOUCHED;
    printf("  the number %.17g:\n", numbers[i]);
    failure_count += report(status == statuses[i] && value == expected_value, "json_node_to_int() takes it only when an int holds it");
    double number = numbers[i];
    const int old_value = json_number_value_to_int(&number);
    failure_count += report(old_value == values[i], "json_number_value_to_int() gives it, or 0");
  }
  return failure_count;
}

/**
 * Gives no value to the three functions that take one.
 *
 * @return int
 *   The number of failures.
 */
static int check_missing_values(void) {
  int failure_count = 0;
  const double double_value = json_value_to_double(NULL);
  const int is_nan = (isnan(double_value) != 0);
  failure_count += report(is_nan, "json_value_to_double() gives NaN for no value");
  const int int_value = json_number_value_to_int(NULL);
  failure_count += report(int_value == 0, "json_number_value_to_int() gives 0 for no value");
  errno = 0;
  const long double long_double_value = json_number_string_value_to_long_double(NULL);
  const int error = errno;
  failure_count += report(long_double_value == 0.0L && error == EINVAL, "json_number_string_value_to_long_double() says EINVAL for no value");
  return failure_count;
}

/** {@inheritdoc} */
int run_json_node_number_unit_tests(void) {
  int (*checks[])(void) = {
    check_right_nodes,
    check_wrong_nodes,
    check_exchanged_types,
    check_int_limits,
    check_missing_values
  };
  const size_t check_count = sizeof(checks) / sizeof(checks[0]);
  int failure_count = 0;
  for (size_t i = 0; i < check_count; i++) {
    failure_count += checks[i]();
  }
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
