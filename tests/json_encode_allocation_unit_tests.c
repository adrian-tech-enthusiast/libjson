#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/json.h"
#include "json_encode_allocation_unit_tests.h"
#include "malloc_wrapper.h"

/**
 * These checks need the wrapper in tests/malloc_wrapper.c, which only the build
 * that defines JSON_TEST_MALLOC_WRAPPER has. Every other build leaves them out.
 */
#ifdef JSON_TEST_MALLOC_WRAPPER

/**
 * The length of a string that is long enough to be written in several parts.
 */
#define LONG_STRING_LENGTH 1000

/**
 * Checks that json_encode() gives NULL when any step that needs memory fails.
 *
 * The memory checks that run the tests find a text that isn't freed.
 *
 * @param const char *document
 *   The document to read and to write again, in the form json_encode() writes.
 *
 * @return int
 *   EXIT_SUCCESS if every failure gives NULL, otherwise EXIT_FAILURE.
 */
static int check_json_encode_allocation_failures(const char *document) {
  struct json *decoded = json_decode(document);
  if (decoded == NULL) {
    printf("Test Failed: the document to encode could not be read.\n");
    return EXIT_FAILURE;
  }
  // Count the calls of one encoding that succeeds.
  malloc_wrapper_reset();
  char *text = json_encode(decoded);
  const int call_count = malloc_wrapper_call_count();
  if (text == NULL || strcmp(text, document) != 0) {
    printf("Test Failed: the document is written as %s, expected %s.\n", (text != NULL) ? text : "NULL", document);
    free(text);
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  free(text);
  // Fail each of these calls in turn.
  int exit_status = EXIT_SUCCESS;
  for (int call_to_fail = 1; call_to_fail <= call_count; ++call_to_fail) {
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(call_to_fail);
    char *failed_text = json_encode(decoded);
    // Nothing fails any more from here on.
    malloc_wrapper_reset();
    if (failed_text != NULL) {
      printf("Test Failed: json_encode() gave a text although call %d of %d failed.\n", call_to_fail, call_count);
      free(failed_text);
      exit_status = EXIT_FAILURE;
    }
  }
  json_destroy(decoded);
  if (exit_status == EXIT_SUCCESS) {
    printf("Test Passed: json_encode() gives NULL for each of its %d calls that failed in turn.\n", call_count);
  }
  return exit_status;
}

/** {@inheritdoc} */
int run_json_encode_allocation_unit_tests(void) {
  // A value of every type, and escapes in a key and in a value.
  if (check_json_encode_allocation_failures("{\"a\\n\":\"b\\\"c\\u0001\",\"d\":[1,true,null,{},[]]}") == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // A long string: the letter a, LONG_STRING_LENGTH times, between two quotes.
  char document[LONG_STRING_LENGTH + sizeof("\"\"")];
  memset(document, 'a', sizeof(document));
  document[0] = '"';
  document[LONG_STRING_LENGTH + 1] = '"';
  document[LONG_STRING_LENGTH + 2] = '\0';
  return check_json_encode_allocation_failures(document);
}

#endif // JSON_TEST_MALLOC_WRAPPER
