/**
 * @file json_add_unit_tests.h
 * @brief The tests of json_array_add() and json_object_add().
 */

#ifndef JSON_ADD_UNIT_TESTS_H
#define JSON_ADD_UNIT_TESTS_H

/**
 * Test adding: what is accepted, what is refused, and that a refused tree stays as it was.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_json_add_unit_tests(void);

#endif // JSON_ADD_UNIT_TESTS_H
