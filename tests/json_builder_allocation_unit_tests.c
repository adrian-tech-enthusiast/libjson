#include <stdio.h>
#include <stdlib.h>
#include "../include/json.h"
#include "json_builder_allocation_unit_tests.h"
#include "malloc_wrapper.h"

// These checks need the malloc wrapper, which only the build that defines
// JSON_TEST_MALLOC_WRAPPER and links the test app with -Wl,--wrap=malloc
// provides; every other build compiles them away.
#ifdef JSON_TEST_MALLOC_WRAPPER

/**
 * Check that json_number returns NULL when one of its allocations fails.
 *
 * The check counts the allocations of one successful call, checks the node
 * it builds, then fails each of those calls in turn and requires NULL back:
 * json_number writes the number through its malloc result, so an unchecked
 * allocation would crash the test app instead of failing cleanly.
 *
 * @return int
 *   EXIT_SUCCESS if every failing allocation returns NULL and the
 *   successful call builds the number node, otherwise EXIT_FAILURE.
 */
static int check_json_number_allocation_failures(void) {
  // Count the allocations of one successful call, no failing call armed.
  malloc_wrapper_reset();
  struct json *node = json_number(3.14);
  int allocation_count = malloc_wrapper_call_count();
  if (node == NULL) {
    fprintf(stderr, "Error: json_number returned NULL with no failing call.\n");
    return EXIT_FAILURE;
  }
  // Check the successful call still builds the number node under the wrapper.
  if (node->type != JSON_number || *(double *)node->value != 3.14) {
    fprintf(stderr, "Error: json_number did not build the number 3.14 node under the wrapper.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  json_destroy(node);

  // Fail each allocation in turn; json_number must return NULL every time.
  for (int call_to_fail = 1; call_to_fail <= allocation_count; ++call_to_fail) {
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(call_to_fail);
    struct json *failed_node = json_number(3.14);
    // Disarm the wrapper before reporting, so nothing else runs failed.
    malloc_wrapper_reset();
    if (failed_node != NULL) {
      fprintf(stderr, "Error: json_number returned a node with its %d-th allocation failing.\n", call_to_fail);
      json_destroy(failed_node);
      return EXIT_FAILURE;
    }
  }
  printf("json_number returned NULL for each of its %d allocations failing in turn.\n", allocation_count);
  return EXIT_SUCCESS;
}

/**
 * Check that json_bool returns NULL when one of its allocations fails.
 *
 * The check counts the allocations of one successful call, checks the node
 * it builds, then fails each of those calls in turn and requires NULL back:
 * json_bool writes the boolean through its malloc result, so an unchecked
 * allocation would crash the test app instead of failing cleanly.
 *
 * @return int
 *   EXIT_SUCCESS if every failing allocation returns NULL and the
 *   successful call builds the boolean node, otherwise EXIT_FAILURE.
 */
static int check_json_bool_allocation_failures(void) {
  // Count the allocations of one successful call, no failing call armed.
  malloc_wrapper_reset();
  struct json *node = json_bool(1);
  int allocation_count = malloc_wrapper_call_count();
  if (node == NULL) {
    fprintf(stderr, "Error: json_bool returned NULL with no failing call.\n");
    return EXIT_FAILURE;
  }
  // Check the successful call still builds the boolean node under the wrapper.
  if (node->type != JSON_boolean || *(int *)node->value != 1) {
    fprintf(stderr, "Error: json_bool did not build the boolean node under the wrapper.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  json_destroy(node);

  // Fail each allocation in turn; json_bool must return NULL every time.
  for (int call_to_fail = 1; call_to_fail <= allocation_count; ++call_to_fail) {
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(call_to_fail);
    struct json *failed_node = json_bool(1);
    // Disarm the wrapper before reporting, so nothing else runs failed.
    malloc_wrapper_reset();
    if (failed_node != NULL) {
      fprintf(stderr, "Error: json_bool returned a node with its %d-th allocation failing.\n", call_to_fail);
      json_destroy(failed_node);
      return EXIT_FAILURE;
    }
  }
  printf("json_bool returned NULL for each of its %d allocations failing in turn.\n", allocation_count);
  return EXIT_SUCCESS;
}

/**
 * {@inheritdoc}
 */
int run_json_builder_allocation_unit_tests(void) {
  if (check_json_number_allocation_failures() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_bool_allocation_failures() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

#endif /* JSON_TEST_MALLOC_WRAPPER */
