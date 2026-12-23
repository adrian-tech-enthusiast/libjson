#include <stdio.h>
#include <stdlib.h>
#include "../include/json.h"
#include "json_decode_allocation_unit_tests.h"
#include "malloc_wrapper.h"

/**
 * These checks need the allocation wrapper, which only the build that defines
 * JSON_TEST_MALLOC_WRAPPER and links the test app with -Wl,--wrap=malloc and
 * -Wl,--wrap=st_copy_string provides; every other build compiles them away.
 */
#ifdef JSON_TEST_MALLOC_WRAPPER

/**
 * Check that json_decode returns NULL when one of its allocations fails.
 *
 * The check counts the allocations of one successful decode of a document
 * with a number member, an array member that holds an object with a boolean,
 * and a string member whose key and value have escapes, then fails each of
 * those calls in turn and requires NULL back.
 * A failed allocation reaches the decoders' failure paths, the ones that
 * free what was decoded so far: the two allocation-failure paths of the
 * container decoders, which free a single node today and leak the rest of
 * the tree. The memory checks that run the tests fail the run while any
 * node leaks on a failure path.
 *
 * @return int
 *   EXIT_SUCCESS if the successful decode builds the tree and every
 *   failing allocation returns NULL, otherwise EXIT_FAILURE.
 */
static int check_json_decode_allocation_failures(void) {
  // The document whose successful decode counts the allocations.
  const char *document = "{\"a\":1,\"b\":[1,2,{\"e\":true}],\"c\\n\":\"d\\u00e9\"}";

  // Count the allocations of one successful decode, no failing call armed.
  malloc_wrapper_reset();
  struct json *decoded = json_decode(document);
  int allocation_count = malloc_wrapper_call_count();
  if (decoded == NULL) {
    fprintf(stderr, "Error: json_decode returned NULL with no failing call.\n");
    return EXIT_FAILURE;
  }
  // Free the tree the successful decode built.
  json_destroy(decoded);

  // Fail each allocation in turn; json_decode must return NULL every time.
  for (int call_to_fail = 1; call_to_fail <= allocation_count; ++call_to_fail) {
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(call_to_fail);
    struct json *failed_decode = json_decode(document);
    // Disarm the wrapper before reporting, so nothing else runs failed.
    malloc_wrapper_reset();
    if (failed_decode != NULL) {
      fprintf(stderr, "Error: json_decode returned a tree with its %d-th allocation failing.\n", call_to_fail);
      json_destroy(failed_decode);
      return EXIT_FAILURE;
    }
  }
  printf("json_decode returned NULL for each of its %d allocations failing in turn.\n", allocation_count);
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_json_decode_allocation_unit_tests(void) {
  if (check_json_decode_allocation_failures() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

#endif // JSON_TEST_MALLOC_WRAPPER
