/**
 * @file json_open_unit_tests.h
 * @brief The tests of json_open().
 */

#ifndef JSON_OPEN_UNIT_TESTS_H
#define JSON_OPEN_UNIT_TESTS_H

/**
 * Test a right file, a wrong one, an empty one, and one that isn't there.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_json_open_unit_tests(void);

#endif // JSON_OPEN_UNIT_TESTS_H
