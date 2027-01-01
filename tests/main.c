/*
  +----------------------------------------------------------------------+
  | Copyright 2024-2026 Adrián Morelos                                   |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file main.c
 * @brief Run every group of tests, each file in a folder of its own.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdlib.h>
#include <allocator_counter.h>
#include <test.h>
#include "allocation_unit_tests.h"
#include "json_add_unit_tests.h"
#include "json_create_unit_tests.h"
#include "json_decode_unit_tests.h"
#include "json_destroy_unit_tests.h"
#include "json_encode_unit_tests.h"
#include "json_error_unit_tests.h"
#include "json_find_unit_tests.h"
#include "json_language_unit_tests.h"
#include "json_limits_unit_tests.h"
#include "json_node_unit_tests.h"
#include "json_open_unit_tests.h"
#include "json_round_trip_unit_tests.h"
#include "json_save_unit_tests.h"
#include "json_string_unit_tests.h"

/**
 * The groups, in the order in which they run. One that writes files has a new folder for them, so
 * that two runs at the same time don't write the same files.
 */
static const struct unit_test_group groups[] = {
  {"json_decode()", run_json_decode_unit_tests, NULL},
  {"the reason and its place", run_json_error_unit_tests, "build"},
  {"json_open()", run_json_open_unit_tests, "build"},
  {"json_encode()", run_json_encode_unit_tests, NULL},
  {"strings and their escapes", run_json_string_unit_tests, "build"},
  {"stray bytes and depth", run_json_limits_unit_tests, NULL},
  {"json_save()", run_json_save_unit_tests, "build"},
  {"new nodes", run_json_create_unit_tests, NULL},
  {"adding children", run_json_add_unit_tests, NULL},
  {"json_detach() and json_destroy()", run_json_destroy_unit_tests, NULL},
  {"finding nodes", run_json_find_unit_tests, NULL},
  {"looking at nodes", run_json_node_unit_tests, NULL},
  {"numbers in every language", run_json_language_unit_tests, NULL},
  {"random trees and texts", run_json_round_trip_unit_tests, NULL},
  {"missing memory", run_allocation_unit_tests, "build"},
};

/**
 * Run the tests.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed, and no group left a file, an open one or a block of
 *   memory; otherwise EXIT_FAILURE.
 */
int main(void) {
  struct allocator_counter *counter = allocator_counter_of_program();
  if (allocator_counter_install(counter) != 0) {
    // The program ends with a failure anyway.
    (void)unit_test_report("the counter", "it stands before malloc()", false);
    return EXIT_FAILURE;
  }
  size_t group_count = sizeof(groups) / sizeof(groups[0]);
  return unit_test_run_counted_groups(groups, group_count, allocator_counter_blocks_of_context, counter);
}
