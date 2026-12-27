/**
 * @file json_limits_unit_tests.h
 * @brief The tests of what may stand between the parts of a text, and of deep trees.
 */

#ifndef JSON_LIMITS_UNIT_TESTS_H
#define JSON_LIMITS_UNIT_TESTS_H

/**
 * Test every byte between two parts, and trees with more levels than a text may have.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_json_limits_unit_tests(void);

#endif // JSON_LIMITS_UNIT_TESTS_H
