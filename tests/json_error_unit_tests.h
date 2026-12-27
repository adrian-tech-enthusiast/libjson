/**
 * @file json_error_unit_tests.h
 * @brief The tests of the reasons, and of json_error_text().
 */

#ifndef JSON_ERROR_UNIT_TESTS_H
#define JSON_ERROR_UNIT_TESTS_H

/**
 * Test the reason and the place for each mistake in a text and in a file.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_json_error_unit_tests(void);

#endif // JSON_ERROR_UNIT_TESTS_H
