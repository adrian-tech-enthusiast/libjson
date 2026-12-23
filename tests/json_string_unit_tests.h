#ifndef JSON_STRING_UNIT_TESTS_H
#define JSON_STRING_UNIT_TESTS_H

/**
 * Runs the unit tests for the strings in a JSON text.
 *
 * Each check runs for a value and for a key:
 * - every escape gives its character, and \uXXXX gives UTF-8;
 * - a string that never closes, an unknown or cut escape, half of a surrogate
 *   pair and a control character that isn't escaped are refused;
 * - a quote, a backslash and every control character are written as an escape,
 *   and all other characters stay as they are;
 * - random strings, written and read back, are the same.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_string_unit_tests(void);

#endif // JSON_STRING_UNIT_TESTS_H
