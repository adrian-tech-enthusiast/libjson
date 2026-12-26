#ifndef JSON_VALUE_UNIT_TESTS_H
#define JSON_VALUE_UNIT_TESTS_H

/**
 * Runs the JSON value conversion unit tests.
 *
 * This function checks the three conversion functions of the public header:
 * json_value_to_double reads back the double a number node holds, over a
 * table of exact values and over a node built with json_number;
 * json_number_value_to_int casts the double to an int, which truncates
 * toward zero, over a table of values and their expected ints; and
 * json_number_string_value_to_long_double converts the numeric string a
 * string node holds, over the strings of a table, over the st_ldtos conversion
 * of four numbers whose exact decimal has at most 13 decimals, and over the
 * strings that are not one number, which must convert to 0, and each of the
 * three conversions with a pointer to a const value. If a check fails, an
 * error message is printed to stderr.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_value_unit_tests(void);

#endif // JSON_VALUE_UNIT_TESTS_H
