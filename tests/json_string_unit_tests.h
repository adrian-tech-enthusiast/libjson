/**
 * @file json_string_unit_tests.h
 * @brief The tests of strings and their escapes.
 */

#ifndef JSON_STRING_UNIT_TESTS_H
#define JSON_STRING_UNIT_TESTS_H

/**
 * Test every escape in values and in keys, from a text to a tree and back.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_json_string_unit_tests(void);

#endif // JSON_STRING_UNIT_TESTS_H
