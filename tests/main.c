#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <test.h>
#include "allocation_unit_tests.h"
#include "json_array_member_unit_tests.h"
#include "json_builder_unit_tests.h"
#include "json_count_unit_tests.h"
#include "json_decode_unit_tests.h"
#include "json_destroy_unit_tests.h"
#include "json_encode_unit_tests.h"
#include "json_error_unit_tests.h"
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
 * A group of tests.
 */
struct test_group {
  /**
   * What the group tests, for the line above its results.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Runs the tests, and gives EXIT_SUCCESS or EXIT_FAILURE.
   *
   * @var int (*run)(void).
   */
  int (*run)(void);
};

/**
 * All groups that need no control over the memory.
 */
static const struct test_group test_groups[] = {
  {"json_decode()", run_json_decode_unit_tests},
  {"the reason and its place", run_json_error_unit_tests},
  {"json_open()", run_json_open_unit_tests},
  {"json_encode()", run_json_encode_unit_tests},
  {"strings and their escapes", run_json_string_unit_tests},
  {"stray bytes and depth", run_json_limits_unit_tests},
  {"json_find_node()", run_json_iterator_unit_tests},
  {"json_save()", run_json_save_unit_tests},
  {"json_destroy()", run_json_destroy_unit_tests},
  {"json builders", run_json_builder_unit_tests},
  {"json_push()", run_json_push_unit_tests},
  {"members in arrays", run_json_array_member_unit_tests},
  {"json_count()", run_json_count_unit_tests},
  {"the numbers of nodes", run_json_node_number_unit_tests},
  {"numbers in every language", run_json_language_unit_tests},
  {"calls with something missing", run_json_missing_unit_tests},
  {"json value conversions", run_json_value_unit_tests},
  {"json round trips", run_json_round_trip_unit_tests}
};

/**
 * Room for the name of a check: its text, and two numbers of up to 20 digits.
 */
#define MAIN_NAME_SIZE 80

/**
 * Runs all tests, and checks after each group that no block is left.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed, otherwise EXIT_FAILURE.
 */
int main(void) {
  // The counter stands before malloc(), and has to stay as long as the program
  // uses memory.
  static struct allocator_counter counter;
  if (allocator_counter_start(&counter, NULL) != 0) {
    return unit_test_report("allocator_counter_start()", 0, "the counter could not be started");
  }
  const struct allocator counting_allocator = allocator_counter_functions(&counter);
  if (allocator_set(&counting_allocator) != 0) {
    return unit_test_report("allocator_set()", 0, "the counter could not be set as the allocator");
  }

  for (size_t i = 0; i < sizeof(test_groups) / sizeof(test_groups[0]); i++) {
    printf("\n------------------------------ Unit Test: %s ------------------------------\n", test_groups[i].name);
    const int status = test_groups[i].run();
    const size_t block_count = allocator_counter_blocks(&counter);
    char name[MAIN_NAME_SIZE];
    snprintf(name, sizeof(name), "%zu blocks are left after test group %zu", block_count, i + 1);
    const int left = unit_test_report("allocator_counter_blocks()", block_count == 0, name);
    if ((status != EXIT_SUCCESS) || (left != 0)) {
      return EXIT_FAILURE;
    }
  }
  printf("\n------------------------------ Unit Test: missing memory ------------------------------\n");
  return run_allocation_unit_tests(&counter);
}
