/**
 * @file json_destroy_unit_tests.h
 * @brief The tests of json_detach() and json_destroy().
 */

#ifndef JSON_DESTROY_UNIT_TESTS_H
#define JSON_DESTROY_UNIT_TESTS_H

/**
 * Test taking nodes out of a tree and freeing them, from every side.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_json_destroy_unit_tests(void);

#endif // JSON_DESTROY_UNIT_TESTS_H
