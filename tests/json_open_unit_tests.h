#ifndef JSON_OPEN_UNIT_TESTS_H
#define JSON_OPEN_UNIT_TESTS_H

/**
 * Runs the JSON open unit tests.
 *
 * This function writes a file holding invalid JSON under build/, opens it
 * with json_open(), and checks that the open returns NULL; the memory
 * checks that run the tests fail the run while any node decoded before the
 * failure leaks. The test file is removed after the check. If the check
 * fails, an error message is printed to stderr.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_open_unit_tests(void);

#endif
