#ifndef JSON_MISSING_UNIT_TESTS_H
#define JSON_MISSING_UNIT_TESTS_H

/**
 * Runs the unit tests for calls with something missing.
 *
 * The tests leave out the text or the node, the name in a path, the value of a
 * node, the element at an index, or a type that the library knows.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_missing_unit_tests(void);

#endif // JSON_MISSING_UNIT_TESTS_H
