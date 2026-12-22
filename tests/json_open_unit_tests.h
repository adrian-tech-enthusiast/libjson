#ifndef JSON_OPEN_UNIT_TESTS_H
#define JSON_OPEN_UNIT_TESTS_H

/**
 * Runs the JSON open unit tests.
 *
 * This function checks json_open on three files under build/: it writes a
 * valid JSON document, opens it, and checks that the open returns the
 * decoded tree; it writes a file holding invalid JSON and checks that the
 * open returns NULL, the memory checks that run the tests failing the run
 * while any node decoded before the failure leaks; and it opens a path no
 * file is ever written to, checking that the open returns NULL. The test
 * files are removed after the checks. If a check fails, an error message is
 * printed to stderr.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_open_unit_tests(void);

#endif // JSON_OPEN_UNIT_TESTS_H
