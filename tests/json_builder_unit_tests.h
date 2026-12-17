#ifndef JSON_BUILDER_UNIT_TESTS_H
#define JSON_BUILDER_UNIT_TESTS_H

/**
 * Runs the JSON builder unit tests.
 *
 * This function checks the builders that the memory checks found leaks in.
 * It calls json_object_number_string three times with the same key and
 * number, checks each node the call builds, and destroys each node, so the
 * heap checks that run the tests - CI's LeakSanitizer run and Valgrind's
 * Memcheck - see every string the builder converts. If a check fails, an
 * error message is printed to stderr.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_builder_unit_tests(void);

#endif
