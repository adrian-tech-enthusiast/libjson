/**
 * @file json_language_unit_tests.h
 * @brief The tests of numbers in languages with a decimal comma.
 */

#ifndef JSON_LANGUAGE_UNIT_TESTS_H
#define JSON_LANGUAGE_UNIT_TESTS_H

/**
 * Test that numbers are read and written with a point, whatever language the program has set.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_json_language_unit_tests(void);

#endif // JSON_LANGUAGE_UNIT_TESTS_H
