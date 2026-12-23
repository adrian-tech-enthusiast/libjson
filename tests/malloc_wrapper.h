#ifndef MALLOC_WRAPPER_H
#define MALLOC_WRAPPER_H

/**
 * Reset the call counter and stop failing calls.
 *
 * The wrapper (tests/malloc_wrapper.c) counts every allocation call of the
 * test app since the last reset, and fails one of them on request, so a test
 * can run each allocation failure path of a function in turn. The calls are
 * those to malloc() and to the functions of libstr that allocate:
 * st_copy_string(), st_create_empty(), st_expand_string(), st_append_string()
 * and st_append_double(). These functions exist only in a build that defines
 * JSON_TEST_MALLOC_WRAPPER and links the test app with -Wl,--wrap for each of
 * them; every other build compiles the wrapper away.
 */
void malloc_wrapper_reset(void);

/**
 * Fail the call_number-th allocation call since the last reset.
 *
 * @param int call_number
 *   The 1-based number of the call to fail; 0 fails no call.
 */
void malloc_wrapper_fail_call_number(int call_number);

/**
 * The number of allocation calls seen since the last reset.
 *
 * @return int
 *   The number of calls the wrapper has seen.
 */
int malloc_wrapper_call_count(void);

#endif // MALLOC_WRAPPER_H
