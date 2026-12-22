#ifndef JSON_SAVE_UNIT_TESTS_H
#define JSON_SAVE_UNIT_TESTS_H

/**
 * Runs the JSON save unit tests.
 *
 * This function builds a JSON object with the builder functions, then
 * checks json_save on its three paths: it saves the object to a file
 * under build/, reads the file back, and checks that it holds the
 * object's JSON encoding; it saves to a path under a directory that
 * does not exist, checking that json_save reports the write failure; and
 * it saves an object holding a NaN number, which the encode refuses,
 * checking that json_save reports the write failure and writes no file.
 * The test files are removed after the checks. If a check fails, an error
 * message is printed to stderr.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_save_unit_tests(void);

#endif // JSON_SAVE_UNIT_TESTS_H
