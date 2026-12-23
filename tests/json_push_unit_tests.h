#ifndef JSON_PUSH_UNIT_TESTS_H
#define JSON_PUSH_UNIT_TESTS_H

/**
 * Runs the unit tests for json_push() and for the sizes that
 * json_push_multiple() takes.
 *
 * The tests give it no container and no child, a container of each type with one
 * item, with none and with a size below 0, and check the order and the links
 * of the children: in a new array, in a decoded one, with a child that brings its
 * own siblings, after a program took a child out by hand, and in a long array.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_push_unit_tests(void);

#endif // JSON_PUSH_UNIT_TESTS_H
