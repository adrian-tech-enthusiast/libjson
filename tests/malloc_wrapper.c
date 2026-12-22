#include <stddef.h>
#include "malloc_wrapper.h"

/**
 * The wrapper serves the build that links the test app with
 * -Wl,--wrap=malloc and -Wl,--wrap=st_copy_string and defines
 * JSON_TEST_MALLOC_WRAPPER (the canonical test build, .github/build.sh);
 * every other build compiles it away.
 */
#ifdef JSON_TEST_MALLOC_WRAPPER

/**
 * The C library's malloc(): the linker gives it this name when it redirects
 * every call of the app to __wrap_malloc().
 *
 * @param size_t size
 *   The number of bytes to allocate.
 *
 * @return void*
 *   The new block; otherwise NULL.
 */
void *__real_malloc(size_t size);

/**
 * Serve one malloc call of the test app.
 *
 * The linker redirects every malloc call in the app here
 * (-Wl,--wrap=malloc). It counts the call and either fails it, when the
 * test asked for this call number to fail, or serves it from the real
 * allocator.
 *
 * @param size_t size
 *   The number of bytes to allocate.
 *
 * @return void*
 *   The allocated block, or NULL for the call number the test asked to
 *   fail.
 */
void *__wrap_malloc(size_t size);

/**
 * libstr's st_copy_string(): the linker gives it this name when it redirects
 * every call of the app to __wrap_st_copy_string().
 *
 * @param const char *string
 *   The string to copy.
 *
 * @return char*
 *   The copy; otherwise NULL.
 */
char *__real_st_copy_string(const char *string);

/**
 * Serve one st_copy_string call of the test app.
 *
 * The linker redirects every st_copy_string call in the app here
 * (-Wl,--wrap=st_copy_string). It counts the call and either fails it, when
 * the test asked for this call number to fail, or serves it from the real
 * st_copy_string. st_copy_string allocates inside libstr's shared library,
 * so the app's malloc wrapper cannot reach that allocation; this wrapper
 * fails it the same way, with the same counter and the same failing call
 * number.
 *
 * @param const char *string
 *   The string to copy.
 *
 * @return char*
 *   The copied string, or NULL for the call number the test asked to fail.
 */
char *__wrap_st_copy_string(const char *string);

/**
 * The number of allocation calls (malloc and st_copy_string together) since
 * the last reset, and the number of the call to fail (0 fails none). The
 * tests are single-threaded, so plain globals need no lock.
 */
static int call_count = 0;
static int fail_call_number = 0;

/** {@inheritdoc} */
void malloc_wrapper_reset(void) {
  call_count = 0;
  fail_call_number = 0;
}

/** {@inheritdoc} */
void malloc_wrapper_fail_call_number(int call_number) {
  fail_call_number = call_number;
}

/** {@inheritdoc} */
int malloc_wrapper_call_count(void) {
  return call_count;
}

/** {@inheritdoc} */
void *__wrap_malloc(size_t size) {
  // Count the call.
  call_count = call_count + 1;
  // Fail the call the test asked for, and only that one.
  if (fail_call_number != 0 && call_count == fail_call_number) {
    return NULL;
  }
  // Serve every other call from the real allocator.
  return __real_malloc(size);
}

/** {@inheritdoc} */
char *__wrap_st_copy_string(const char *string) {
  // Count the call.
  call_count = call_count + 1;
  // Fail the call the test asked for, and only that one.
  if (fail_call_number != 0 && call_count == fail_call_number) {
    return NULL;
  }
  // Serve every other call from the real st_copy_string.
  return __real_st_copy_string(string);
}

#endif // JSON_TEST_MALLOC_WRAPPER
