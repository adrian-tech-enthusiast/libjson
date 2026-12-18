#ifndef JSON_COPY_UNIT_TESTS_H
#define JSON_COPY_UNIT_TESTS_H

/**
 * Runs the JSON string copy unit tests.
 *
 * This function checks json_copy_string on its own: the copy equals the
 * text, the copy is a separate buffer, the empty string copies, and a
 * failed allocation returns NULL. The checks exist only in a build that
 * defines JSON_TEST_MALLOC_WRAPPER and links the test app with
 * -Wl,--wrap=malloc (see tests/malloc_wrapper.c), because the
 * failed-allocation check needs the wrapper. If a check fails, an error
 * message is printed to stderr.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_copy_unit_tests(void);

#endif
