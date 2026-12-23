#include <stddef.h>
#include <strutils.h>
#include "malloc_wrapper.h"

/**
 * The wrapper serves the build that links the test app with -Wl,--wrap for each
 * function below and defines JSON_TEST_MALLOC_WRAPPER (the canonical test build,
 * .github/build.sh); every other build compiles it away.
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
 * libstr's st_create_empty(): the linker gives it this name when it redirects every
 * call of the app to __wrap_st_create_empty().
 *
 * @param const size_t string_size
 *   The size of the empty text.
 *
 * @return struct string_tokenizer*
 *   The tokenizer; otherwise NULL.
 */
struct string_tokenizer *__real_st_create_empty(const size_t string_size);

/**
 * Serves one st_create_empty() call of the test app: it fails the call that the
 * test asked for, and passes every other one on.
 *
 * @param const size_t string_size
 *   The size of the empty text.
 *
 * @return struct string_tokenizer*
 *   The tokenizer, or NULL for the call the test asked to fail.
 */
struct string_tokenizer *__wrap_st_create_empty(const size_t string_size);

/**
 * libstr's st_expand_string(): the linker gives it this name when it redirects every
 * call of the app to __wrap_st_expand_string().
 *
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 * @param const size_t size
 *   The number of characters to make room for.
 *
 * @return int
 *   0 when there is room, otherwise 1.
 */
int __real_st_expand_string(struct string_tokenizer *tokenizer, const size_t size);

/**
 * Serves one st_expand_string() call of the test app: it fails the call that the
 * test asked for, and passes every other one on.
 *
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 * @param const size_t size
 *   The number of characters to make room for.
 *
 * @return int
 *   What libstr returns, or 1 for the call the test asked to fail.
 */
int __wrap_st_expand_string(struct string_tokenizer *tokenizer, const size_t size);

/**
 * libstr's st_append_string(): the linker gives it this name when it redirects every
 * call of the app to __wrap_st_append_string().
 *
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 * @param const char *string
 *   The text to append.
 *
 * @return int
 *   0 when the text was appended, otherwise 1.
 */
int __real_st_append_string(struct string_tokenizer *tokenizer, const char *string);

/**
 * Serves one st_append_string() call of the test app: it fails the call that the
 * test asked for, and passes every other one on.
 *
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 * @param const char *string
 *   The text to append.
 *
 * @return int
 *   What libstr returns, or 1 for the call the test asked to fail.
 */
int __wrap_st_append_string(struct string_tokenizer *tokenizer, const char *string);

/**
 * libstr's st_append_double(): the linker gives it this name when it redirects every
 * call of the app to __wrap_st_append_double().
 *
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 * @param const double *value
 *   The number to append.
 *
 * @return int
 *   0 when the number was appended, otherwise 1.
 */
int __real_st_append_double(struct string_tokenizer *tokenizer, const double *value);

/**
 * Serves one st_append_double() call of the test app: it fails the call that the
 * test asked for, and passes every other one on.
 *
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 * @param const double *value
 *   The number to append.
 *
 * @return int
 *   What libstr returns, or 1 for the call the test asked to fail.
 */
int __wrap_st_append_double(struct string_tokenizer *tokenizer, const double *value);

/**
 * The number of calls to the wrapped functions since the last reset, all
 * counted together, and the number of the call to fail (0 fails none). The
 * tests are single-threaded, so plain globals need no lock.
 */
static int call_count = 0;
static int fail_call_number = 0;

/**
 * Counts one call, and says whether it is the one to fail.
 *
 * @return int
 *   1 for the call the test asked to fail, otherwise 0.
 */
static int count_call(void) {
  call_count = call_count + 1;
  if (fail_call_number != 0 && call_count == fail_call_number) {
    return 1;
  }
  return 0;
}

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
  if (count_call() != 0) {
    return NULL;
  }
  return __real_malloc(size);
}

/** {@inheritdoc} */
char *__wrap_st_copy_string(const char *string) {
  if (count_call() != 0) {
    return NULL;
  }
  return __real_st_copy_string(string);
}

/** {@inheritdoc} */
struct string_tokenizer *__wrap_st_create_empty(const size_t string_size) {
  if (count_call() != 0) {
    return NULL;
  }
  return __real_st_create_empty(string_size);
}

/** {@inheritdoc} */
int __wrap_st_expand_string(struct string_tokenizer *tokenizer, const size_t size) {
  if (count_call() != 0) {
    return 1;
  }
  return __real_st_expand_string(tokenizer, size);
}

/** {@inheritdoc} */
int __wrap_st_append_string(struct string_tokenizer *tokenizer, const char *string) {
  if (count_call() != 0) {
    return 1;
  }
  return __real_st_append_string(tokenizer, string);
}

/** {@inheritdoc} */
int __wrap_st_append_double(struct string_tokenizer *tokenizer, const double *value) {
  if (count_call() != 0) {
    return 1;
  }
  return __real_st_append_double(tokenizer, value);
}

#endif // JSON_TEST_MALLOC_WRAPPER
