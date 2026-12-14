#ifndef JSON_ITERATOR_UNIT_TESTS_H
#define JSON_ITERATOR_UNIT_TESTS_H

/**
 * Runs the JSON iterator unit tests.
 *
 * This function builds a nested JSON object with the builder functions, then
 * checks that json_find_node finds the node at each nested path: it verifies
 * the type and the value of the node found for the paths "employee.name",
 * "employee.age" and "employee.city". If a lookup fails or the node at a
 * path does not hold the expected value, an error message is printed to
 * stderr.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_iterator_unit_tests(void);

#endif
