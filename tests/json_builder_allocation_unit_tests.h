#ifndef JSON_BUILDER_ALLOCATION_UNIT_TESTS_H
#define JSON_BUILDER_ALLOCATION_UNIT_TESTS_H

/**
 * Runs the builder allocation failure tests.
 *
 * This function checks json_number and json_bool under a wrapped malloc:
 * it counts the allocations each builder makes with one successful call,
 * then fails each of those calls in turn and requires NULL back, so every
 * allocation failure path of both builders runs. The checks exist only in
 * a build that defines JSON_TEST_MALLOC_WRAPPER and links the test app
 * with -Wl,--wrap=malloc (see tests/malloc_wrapper.c). If a check fails,
 * an error message is printed to stderr.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_builder_allocation_unit_tests(void);

#endif
