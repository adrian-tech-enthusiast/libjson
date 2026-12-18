#include <stdio.h>
#include <stdlib.h>
#include "json_builder_allocation_unit_tests.h"
#include "json_builder_unit_tests.h"
#include "json_copy_unit_tests.h"
#include "json_decode_allocation_unit_tests.h"
#include "json_decode_unit_tests.h"
#include "json_destroy_unit_tests.h"
#include "json_encode_unit_tests.h"
#include "json_iterator_unit_tests.h"
#include "json_open_unit_tests.h"
#include "json_round_trip_unit_tests.h"
#include "json_save_unit_tests.h"
#include "json_value_unit_tests.h"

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
  printf("\n------------------------------ Unit Test: json value conversions ------------------------------\n");
  if (run_json_value_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: json round trips ------------------------------\n");
  if (run_json_round_trip_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  // The allocation failure and copy checks need the wrapper around malloc and
  // strdup, which only the build that defines JSON_TEST_MALLOC_WRAPPER provides
  // (see tests/malloc_wrapper.c).
#ifdef JSON_TEST_MALLOC_WRAPPER
  printf("\n------------------------------ Unit Test: decode allocation failures ------------------------------\n");
  if (run_json_decode_allocation_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: builder allocation failures ------------------------------\n");
  if (run_json_builder_allocation_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
  printf("\n------------------------------ Unit Test: json string copy ------------------------------\n");
  if (run_json_copy_unit_tests() == EXIT_FAILURE) {
    // Unit tests failed.
    return EXIT_FAILURE;
  }
#endif
  printf("\n");
  // Unit tests succeeded.
  return EXIT_SUCCESS;
}
