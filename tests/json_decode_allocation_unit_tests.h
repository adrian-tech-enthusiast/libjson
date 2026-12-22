#ifndef JSON_DECODE_ALLOCATION_UNIT_TESTS_H
#define JSON_DECODE_ALLOCATION_UNIT_TESTS_H

/**
 * Runs the decode allocation failure tests.
 *
 * This function checks json_decode under the allocation wrapper: it counts
 * the allocations one successful decode of a small document makes, then
 * fails each of those calls in turn and requires NULL back, so the
 * decoders' allocation failure paths run and free what they decoded so
 * far. The checks exist only in a build that defines JSON_TEST_MALLOC_WRAPPER
 * and links the test app with -Wl,--wrap=malloc and -Wl,--wrap=st_copy_string
 * (see tests/malloc_wrapper.c). If a check fails, an error message is printed
 * to stderr.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_decode_allocation_unit_tests(void);

#endif // JSON_DECODE_ALLOCATION_UNIT_TESTS_H
