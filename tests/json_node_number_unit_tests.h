#ifndef JSON_NODE_NUMBER_UNIT_TESTS_H
#define JSON_NODE_NUMBER_UNIT_TESTS_H

/**
 * Runs the unit tests for the functions that read the number of a node.
 *
 * json_node_to_double(), json_node_to_int() and json_node_to_long_double() must
 * give the number of a right node, and refuse no node, a node of another type or
 * without a value, and a number that doesn't fit. A refused node leaves the
 * caller's variable alone. The three functions that take a value must stand a
 * missing one, and a number that no int holds.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_node_number_unit_tests(void);

#endif // JSON_NODE_NUMBER_UNIT_TESTS_H
