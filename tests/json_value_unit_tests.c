#include <stdio.h>
#include <stdlib.h>
#include <strutils.h>
#include <allocator.h>
#include "../include/json.h"
#include "json_value_unit_tests.h"

/**
 * Check that json_value_to_double reads back the double a value holds.
 *
 * The value is one heap double, the shape json_number and the decoder store.
 * The check reads each value of the table back through the conversion and
 * requires the same double, then reads the value of a node built with
 * json_number.
 *
 * @return int
 *   EXIT_SUCCESS if every read gives back its double, otherwise
 *   EXIT_FAILURE.
 */
static int check_json_value_to_double(void) {
  // The values to read back: exact decimals, zero, and one tenth, which
  // needs its full precision.
  const double values[] = {0.0, -0.0, 2.5, -1.5, 100000.0, 0.1};
  // The number of values in the table.
  const size_t value_count = sizeof(values) / sizeof(values[0]);
  // Loop through the values.
  for (size_t i = 0; i < value_count; ++i) {
    // The value: one heap double, as a number node stores it.
    double *value = allocator_allocate(1, sizeof(double));
    if (value == NULL) {
      fprintf(stderr, "Error: the value allocation failed.\n");
      return EXIT_FAILURE;
    }
    *value = values[i];
    // Read the value back through the conversion.
    double converted = json_value_to_double(value);
    // Free the value; the conversion copies it.
    allocator_free(value);
    // The conversion must return the same double.
    if (converted != values[i]) {
      fprintf(stderr, "Error: json_value_to_double returned %lf; expected %lf.\n", converted, values[i]);
      return EXIT_FAILURE;
    }
  }
  // Read the value of a node built with json_number.
  struct json *node = json_number(2.5);
  if (node == NULL) {
    fprintf(stderr, "Error: json_number returned NULL.\n");
    return EXIT_FAILURE;
  }
  double node_converted = json_value_to_double(node->value);
  // Free the node; the conversion copied its value.
  json_destroy(node);
  if (node_converted != 2.5) {
    fprintf(stderr, "Error: the node's value read back as %lf; expected 2.5.\n", node_converted);
    return EXIT_FAILURE;
  }
  // Print results.
  printf("json_value_to_double read back every value of the table.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_number_value_to_int casts the double to an int.
 *
 * The cast truncates toward zero: 3.7 becomes 3 and -2.9 becomes -2, and
 * the whole numbers keep their value.
 *
 * @return int
 *   EXIT_SUCCESS if every value converts to its int, otherwise
 *   EXIT_FAILURE.
 */
static int check_json_number_value_to_int(void) {
  // The values to convert.
  const double values[] = {3.7, -2.9, 0.0, 0.5, -0.5, 100.0};
  // The int each value must convert to, one per row: the cast truncates
  // toward zero.
  const int expected[] = {3, -2, 0, 0, 0, 100};
  // The number of rows in the two tables.
  const size_t row_count = sizeof(values) / sizeof(values[0]);
  // Loop through the rows.
  for (size_t i = 0; i < row_count; ++i) {
    // The value: one heap double, as a number node stores it.
    double *value = allocator_allocate(1, sizeof(double));
    if (value == NULL) {
      fprintf(stderr, "Error: the value allocation failed.\n");
      return EXIT_FAILURE;
    }
    *value = values[i];
    // Convert the value.
    int converted = json_number_value_to_int(value);
    // Free the value; the conversion copies it.
    allocator_free(value);
    // The conversion must return the expected int.
    if (converted != expected[i]) {
      fprintf(stderr, "Error: json_number_value_to_int converted %lf to %d; expected %d.\n", values[i], converted, expected[i]);
      return EXIT_FAILURE;
    }
  }
  // Print results.
  printf("json_number_value_to_int converted every value of the table.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_number_string_value_to_long_double converts a table of
 * numeric strings.
 *
 * The decimals of the table are exact in binary, so the conversion's result
 * equals the expected value exactly. The check builds one string node per
 * string and converts its value.
 *
 * @return int
 *   EXIT_SUCCESS if every string converts to its value, otherwise
 *   EXIT_FAILURE.
 */
static int check_number_string_table(void) {
  // The numeric strings to convert.
  const char *numeric_strings[] = {"12.5", "0", "-3.25", "100"};
  // The long double each string must convert to, one per row.
  const long double expected_values[] = {12.5L, 0.0L, -3.25L, 100.0L};
  // The number of rows in the two tables.
  const size_t row_count = sizeof(numeric_strings) / sizeof(numeric_strings[0]);
  // Loop through the rows.
  for (size_t i = 0; i < row_count; ++i) {
    // Build the string node holding the numeric text.
    struct json *node = json_string(numeric_strings[i]);
    if (node == NULL) {
      fprintf(stderr, "Error: json_string returned NULL.\n");
      return EXIT_FAILURE;
    }
    // Convert the node's value.
    long double converted = json_number_string_value_to_long_double(node->value);
    // Free the node; the conversion reads the text only.
    json_destroy(node);
    // The conversion must return the expected value.
    if (converted != expected_values[i]) {
      fprintf(stderr, "Error: json_number_string_value_to_long_double converted '%s' to %Lg; expected %Lg.\n", numeric_strings[i], converted, expected_values[i]);
      return EXIT_FAILURE;
    }
  }
  // Print results.
  printf("json_number_string_value_to_long_double converted every string of the table.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that the st_ldtos conversion of a number converts back through
 * json_number_string_value_to_long_double.
 *
 * The numbers' exact decimal has at most 13 decimals, the precision of the
 * st_ldtos conversion, so the conversion reads the text back as the same long
 * double, and the comparison is exact.
 *
 * @return int
 *   EXIT_SUCCESS if every number converts back, otherwise EXIT_FAILURE.
 */
static int check_ldtos_conversions(void) {
  // The numbers whose conversion converts back exactly.
  const long double numbers[] = {0.5L, 2.5L, -1.25L, 100.0L};
  // The number of values in the table.
  const size_t number_count = sizeof(numbers) / sizeof(numbers[0]);
  // Loop through the numbers.
  for (size_t i = 0; i < number_count; ++i) {
    // The text st_ldtos gives for the number.
    char *text = st_ldtos(numbers[i]);
    if (text == NULL) {
      fprintf(stderr, "Error: st_ldtos(%Lg) returned NULL.\n", numbers[i]);
      return EXIT_FAILURE;
    }
    // Convert the text back.
    long double converted = json_number_string_value_to_long_double(text);
    // Free the text; the conversion reads it only.
    allocator_free(text);
    // The conversion must return the same long double.
    if (converted != numbers[i]) {
      fprintf(stderr, "Error: the conversion of %Lg converted back to %Lg.\n", numbers[i], converted);
      return EXIT_FAILURE;
    }
  }
  // Print results.
  printf("The st_ldtos conversion of every number of the table converted back.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_number_string_value_to_long_double converts the strings
 * that are not one number to 0.
 *
 * The conversion reads the string with strtold(): a string that is not one
 * number, and a string whose number carries text after it, both convert to
 * 0, as the conversion documents.
 *
 * @return int
 *   EXIT_SUCCESS if every invalid string converts to 0, otherwise
 *   EXIT_FAILURE.
 */
static int check_invalid_number_strings(void) {
  // The strings that are not one number.
  const char *invalid_strings[] = {"abc", "12abc"};
  // The number of strings in the table.
  const size_t string_count = sizeof(invalid_strings) / sizeof(invalid_strings[0]);
  // Loop through the strings.
  for (size_t i = 0; i < string_count; ++i) {
    // Build the string node holding the text.
    struct json *node = json_string(invalid_strings[i]);
    if (node == NULL) {
      fprintf(stderr, "Error: json_string returned NULL.\n");
      return EXIT_FAILURE;
    }
    // Convert the node's value; it must convert to 0.
    long double converted = json_number_string_value_to_long_double(node->value);
    // Free the node.
    json_destroy(node);
    // The conversion must return 0.
    if (converted != 0.0L) {
      fprintf(stderr, "Error: '%s' converted to %Lg; expected 0.\n", invalid_strings[i], converted);
      return EXIT_FAILURE;
    }
  }
  // Print results.
  printf("json_number_string_value_to_long_double converted the invalid strings to 0.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_value_to_double takes a pointer to a const value.
 *
 * The double is a const stack variable, so the call only compiles when the
 * parameter is a pointer to const: without it, the build refuses the call
 * for discarding the const.
 *
 * @return int
 *   EXIT_SUCCESS if the const value reads back, otherwise EXIT_FAILURE.
 */
static int check_json_value_to_double_with_const(void) {
  // The value: a const double on the stack.
  const double number_value = 2.5;
  // Read the value back through the conversion.
  double converted = json_value_to_double(&number_value);
  // The conversion must return the same double.
  if (converted != 2.5) {
    fprintf(stderr, "Error: json_value_to_double returned %lf for a const value; expected 2.5.\n", converted);
    return EXIT_FAILURE;
  }
  // Print results.
  printf("json_value_to_double read back a const value.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_number_value_to_int takes a pointer to a const value.
 *
 * The double is a const stack variable, so the call only compiles when the
 * parameter is a pointer to const: without it, the build refuses the call
 * for discarding the const.
 *
 * @return int
 *   EXIT_SUCCESS if the const value converts to its int, otherwise
 *   EXIT_FAILURE.
 */
static int check_json_number_value_to_int_with_const(void) {
  // The value: a const double on the stack.
  const double number_value = 3.7;
  // Convert the value.
  int converted = json_number_value_to_int(&number_value);
  // The conversion must truncate toward zero, as for a non-const value.
  if (converted != 3) {
    fprintf(stderr, "Error: json_number_value_to_int converted a const value to %d; expected 3.\n", converted);
    return EXIT_FAILURE;
  }
  // Print results.
  printf("json_number_value_to_int converted a const value.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_number_string_value_to_long_double takes a pointer to a
 * const string.
 *
 * The string is a const array on the stack, so the call only compiles when
 * the parameter is a pointer to const: without it, the build refuses the
 * call for discarding the const.
 *
 * @return int
 *   EXIT_SUCCESS if the const string converts to its value, otherwise
 *   EXIT_FAILURE.
 */
static int check_number_string_with_const(void) {
  // The string: a const array on the stack.
  const char numeric_string[] = "12.5";
  // Convert the string.
  long double converted = json_number_string_value_to_long_double(numeric_string);
  // The conversion must return the same value as for a non-const string.
  if (converted != 12.5L) {
    fprintf(stderr, "Error: json_number_string_value_to_long_double converted a const string to %Lg; expected 12.5.\n", converted);
    return EXIT_FAILURE;
  }
  // Print results.
  printf("json_number_string_value_to_long_double converted a const string.\n");
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_json_value_unit_tests(void) {
  if (check_json_value_to_double() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_number_value_to_int() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_number_string_table() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_ldtos_conversions() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_invalid_number_strings() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_value_to_double_with_const() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_number_value_to_int_with_const() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_number_string_with_const() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
