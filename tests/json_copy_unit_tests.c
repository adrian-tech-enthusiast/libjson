#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../src/copy.h"
#include "json_copy_unit_tests.h"
#include "malloc_wrapper.h"

// The failed-allocation check needs the allocation wrapper, which only the
// build that defines JSON_TEST_MALLOC_WRAPPER and links the test app with
// -Wl,--wrap=malloc provides; every other build compiles these checks away.
#ifdef JSON_TEST_MALLOC_WRAPPER

/**
 * Check that json_copy_string copies a text into an equal string.
 *
 * The check copies a text and requires the copy to hold the same text.
 *
 * @return int
 *   EXIT_SUCCESS if the copy equals the text, otherwise EXIT_FAILURE.
 */
static int check_json_copy_string_equals_original(void) {
  // Copy the text.
  char *copy = json_copy_string("the quick brown fox");
  if (copy == NULL) {
    fprintf(stderr, "Error: json_copy_string returned NULL for a text that fits.\n");
    return EXIT_FAILURE;
  }
  // The copy holds the text.
  if (strcmp(copy, "the quick brown fox") != 0) {
    fprintf(stderr, "Error: json_copy_string did not copy the text.\n");
    free(copy);
    return EXIT_FAILURE;
  }
  // Free the copy.
  free(copy);
  printf("json_copy_string copied the text into an equal string.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_copy_string copies a text into a separate buffer.
 *
 * The check writes into the copy and requires the text to stay as it was,
 * so a copy that shared the text's buffer fails.
 *
 * @return int
 *   EXIT_SUCCESS if the text is unchanged after writing into the copy,
 *   otherwise EXIT_FAILURE.
 */
static int check_json_copy_string_is_a_separate_buffer(void) {
  // Copy the text.
  const char *text = "a separate buffer";
  char *copy = json_copy_string(text);
  if (copy == NULL) {
    fprintf(stderr, "Error: json_copy_string returned NULL for a text that fits.\n");
    return EXIT_FAILURE;
  }
  // Write into the copy; the text must not change.
  copy[0] = 'A';
  if (strcmp(text, "a separate buffer") != 0) {
    fprintf(stderr, "Error: json_copy_string did not copy into a separate buffer.\n");
    free(copy);
    return EXIT_FAILURE;
  }
  // Free the copy.
  free(copy);
  printf("json_copy_string copied the text into a separate buffer.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_copy_string copies the empty string.
 *
 * The check copies the empty string and requires the copy to be the empty
 * string.
 *
 * @return int
 *   EXIT_SUCCESS if the copy is the empty string, otherwise EXIT_FAILURE.
 */
static int check_json_copy_string_copies_the_empty_string(void) {
  // Copy the empty string.
  char *copy = json_copy_string("");
  if (copy == NULL) {
    fprintf(stderr, "Error: json_copy_string returned NULL for the empty string.\n");
    return EXIT_FAILURE;
  }
  // The copy is the empty string.
  if (strcmp(copy, "") != 0) {
    fprintf(stderr, "Error: json_copy_string did not copy the empty string.\n");
    free(copy);
    return EXIT_FAILURE;
  }
  // Free the copy.
  free(copy);
  printf("json_copy_string copied the empty string.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_copy_string returns NULL when its allocation fails.
 *
 * The copy makes one allocation. The check arms the wrapper to fail it and
 * requires NULL back.
 *
 * @return int
 *   EXIT_SUCCESS if the failed allocation returns NULL, otherwise
 *   EXIT_FAILURE.
 */
static int check_json_copy_string_allocation_failure(void) {
  // Fail the copy's one allocation.
  malloc_wrapper_reset();
  malloc_wrapper_fail_call_number(1);
  char *copy = json_copy_string("a text");
  // Disarm the wrapper before reporting, so nothing else runs failed.
  malloc_wrapper_reset();
  if (copy != NULL) {
    fprintf(stderr, "Error: json_copy_string returned a copy with its allocation failing.\n");
    free(copy);
    return EXIT_FAILURE;
  }
  printf("json_copy_string returned NULL when its allocation failed.\n");
  return EXIT_SUCCESS;
}

/**
 * {@inheritdoc}
 */
int run_json_copy_unit_tests(void) {
  if (check_json_copy_string_equals_original() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_copy_string_is_a_separate_buffer() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_copy_string_copies_the_empty_string() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_copy_string_allocation_failure() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

#endif /* JSON_TEST_MALLOC_WRAPPER */
