#include <stdio.h>
#include <stdlib.h>
#include "json_builder_allocation_unit_tests.h"
#include "json_builder_unit_tests.h"
#include "json_count_unit_tests.h"
#include "json_decode_allocation_unit_tests.h"
#include "json_decode_unit_tests.h"
#include "json_destroy_unit_tests.h"
#include "json_encode_allocation_unit_tests.h"
#include "json_encode_unit_tests.h"
#include "json_iterator_unit_tests.h"
#include "json_language_unit_tests.h"
#include "json_limits_unit_tests.h"
#include "json_missing_unit_tests.h"
#include "json_node_number_unit_tests.h"
#include "json_open_unit_tests.h"
#include "json_push_unit_tests.h"
#include "json_round_trip_unit_tests.h"
#include "json_save_unit_tests.h"
#include "json_string_unit_tests.h"
#include "json_value_unit_tests.h"

/**
 * The allocation failure checks need the wrapper around malloc and libstr's
 * functions that allocate, which only the build that defines
 * JSON_TEST_MALLOC_WRAPPER provides (see tests/malloc_wrapper.c).
 */
#ifdef JSON_TEST_MALLOC_WRAPPER

/**
 * Runs the tests that make allocations fail.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
static int run_allocation_unit_tests(void) {
  printf("\n------------------------------ Unit Test: decode allocation failures ------------------------------\n");
  if (run_json_decode_allocation_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: encode allocation failures ------------------------------\n");
  if (run_json_encode_allocation_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: builder allocation failures ------------------------------\n");
  if (run_json_builder_allocation_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

#endif // JSON_TEST_MALLOC_WRAPPER

/**
 * Runs the tests that link nodes with json_push(), count them, read their numbers,
 * also in other languages, and leave something out.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
static int run_node_unit_tests(void) {
  printf("\n------------------------------ Unit Test: json_push() ------------------------------\n");
  if (run_json_push_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: json_count() ------------------------------\n");
  if (run_json_count_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: the numbers of nodes ------------------------------\n");
  if (run_json_node_number_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: numbers in every language ------------------------------\n");
  if (run_json_language_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: calls with something missing ------------------------------\n");
  if (run_json_missing_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: json value conversions ------------------------------\n");
  if (run_json_value_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

/**
 * Main Unit Testing controller function.
 *
 * @return int
 *   The constant that represent the exit status.
 */
int main(void) {
  printf("------------------------------ Unit Test: json_decode() ------------------------------\n");
  if (run_json_decode_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: json_open() ------------------------------\n");
  if (run_json_open_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: json_encode() ------------------------------\n");
  if (run_json_encode_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: strings and their escapes ------------------------------\n");
  if (run_json_string_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: stray bytes and depth ------------------------------\n");
  if (run_json_limits_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: json_find_node() ------------------------------\n");
  if (run_json_iterator_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: json_save() ------------------------------\n");
  if (run_json_save_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: json_destroy() ------------------------------\n");
  if (run_json_destroy_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: json builders ------------------------------\n");
  if (run_json_builder_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  if (run_node_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: json round trips ------------------------------\n");
  if (run_json_round_trip_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  // Only the test build has the wrapper that these tests need.
#ifdef JSON_TEST_MALLOC_WRAPPER
  if (run_allocation_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
#endif
  printf("\n");
  // Unit tests succeeded.
  return EXIT_SUCCESS;
}
