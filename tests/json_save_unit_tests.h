#ifndef JSON_SAVE_UNIT_TESTS_H
#define JSON_SAVE_UNIT_TESTS_H

/**
 * Runs the JSON save unit tests.
 *
 * This function builds a JSON object with the builder functions, then
 * checks json_save on both of its paths: it saves the object to a file
 * under build/, reads the file back, and checks that it holds the
 * object's JSON encoding; and it saves to a path under a directory that
 * does not exist, checking that json_save reports the write failure.
 * The test file is removed after the checks. If a check fails, an error
 * message is printed to stderr.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_save_unit_tests(void);

#endif
