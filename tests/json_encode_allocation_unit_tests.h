#ifndef JSON_ENCODE_ALLOCATION_UNIT_TESTS_H
#define JSON_ENCODE_ALLOCATION_UNIT_TESTS_H

/**
 * Runs the allocation failure tests for json_encode().
 *
 * The checks fail each step that makes the text grow, one at a time, and
 * expect NULL back. They need the wrapper in tests/malloc_wrapper.c, which only
 * a build that defines JSON_TEST_MALLOC_WRAPPER has.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_encode_allocation_unit_tests(void);

#endif // JSON_ENCODE_ALLOCATION_UNIT_TESTS_H
