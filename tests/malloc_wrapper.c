#include <stddef.h>
#include "malloc_wrapper.h"

// The wrapper serves the build that links the test app with
// -Wl,--wrap=malloc and -Wl,--wrap=strdup and defines JSON_TEST_MALLOC_WRAPPER
// (the canonical test build, .github/build.sh); every other build compiles it
// away.
#ifdef JSON_TEST_MALLOC_WRAPPER

// The real allocator and duplicator: with -Wl,--wrap=malloc and
// -Wl,--wrap=strdup, every malloc and strdup call in the app is redirected to
// the __wrap_ functions below, and the __real_ ones resolve to the libc
// functions themselves.
void *__real_malloc(size_t size);
char *__real_strdup(const char *string);

// The entry points the linker redirects the app's allocation calls to.
void *__wrap_malloc(size_t size);
char *__wrap_strdup(const char *string);

// The number of allocation calls (malloc and strdup together) since the last
// reset, and the number of the call to fail (0 fails none). The tests are
// single-threaded, so plain globals need no lock.
static int call_count = 0;
static int fail_call_number = 0;

/**
 * {@inheritdoc}
 */
void malloc_wrapper_reset(void) {
  call_count = 0;
  fail_call_number = 0;
}

/**
 * {@inheritdoc}
 */
void malloc_wrapper_fail_call_number(int call_number) {
  fail_call_number = call_number;
}

/**
 * {@inheritdoc}
 */
int malloc_wrapper_call_count(void) {
  return call_count;
}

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

/**
 * Serve one strdup call of the test app.
 *
 * The linker redirects every strdup call in the app here
 * (-Wl,--wrap=strdup). It counts the call and either fails it, when the
 * test asked for this call number to fail, or serves it from the real
 * strdup. strdup allocates inside libc, so the malloc wrapper alone
 * cannot fail it; this wrapper fails it the same way, with the same
 * counter and the same failing call number.
 *
 * @param const char* string
 *   The string to duplicate.
 *
 * @return char*
 *   The duplicated string, or NULL for the call number the test asked to
 *   fail.
 */
char *__wrap_strdup(const char *string) {
  // Count the call.
  call_count = call_count + 1;
  // Fail the call the test asked for, and only that one.
  if (fail_call_number != 0 && call_count == fail_call_number) {
    return NULL;
  }
  // Serve every other call from the real strdup.
  return __real_strdup(string);
}

#endif /* JSON_TEST_MALLOC_WRAPPER */
