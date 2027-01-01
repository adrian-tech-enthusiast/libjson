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

#include <stddef.h>
#include <allocator_counter_groups.h>
#include <test.h>
#include "allocation_unit_tests.h"
#include "json_add_member_unit_tests.h"
#include "json_add_unit_tests.h"
#include "json_check_members_unit_tests.h"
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
#include "json_number_text_unit_tests.h"
#include "json_numbers_unit_tests.h"
#include "json_read_list_unit_tests.h"
#include "json_read_member_unit_tests.h"
#include "json_refusal_unit_tests.h"
#include "json_round_trip_unit_tests.h"
#include "json_save_unit_tests.h"
#include "json_sizes_unit_tests.h"
#include "json_string_unit_tests.h"
#include "status_unit_tests.h"

/**
 * The groups, in the order in which they run. One that writes files has a new folder for them, so
 * that two runs at the same time don't write the same files.
 */
static const struct unit_test_group groups[] = {
  {"json_decode()", run_json_decode_unit_tests, NULL},
  {"the reason and its place", run_json_error_unit_tests, "build"},
  {"json_open()", run_json_open_unit_tests, "build"},
  {"json_encode()", run_json_encode_unit_tests, NULL},
  {"trees that can't be written", run_json_refusal_unit_tests, NULL},
  {"strings and their escapes", run_json_string_unit_tests, "build"},
  {"stray bytes and depth", run_json_limits_unit_tests, NULL},
  {"json_save()", run_json_save_unit_tests, "build"},
  {"new nodes", run_json_create_unit_tests, NULL},
  {"adding children", run_json_add_unit_tests, NULL},
  {"json_destroy()", run_json_destroy_unit_tests, NULL},
  {"finding nodes", run_json_find_unit_tests, NULL},
  {"looking at nodes", run_json_node_unit_tests, NULL},
  {"reading members", run_json_read_member_unit_tests, NULL},
  {"reading lists", run_json_read_list_unit_tests, NULL},
  {"json_check_members()", run_json_check_members_unit_tests, NULL},
  {"json_numbers()", run_json_numbers_unit_tests, NULL},
  {"json_add_sizes()", run_json_sizes_unit_tests, NULL},
  {"adding members", run_json_add_member_unit_tests, NULL},
  {"numbers in every language", run_json_language_unit_tests, NULL},
  {"random numbers in two languages", run_json_number_text_unit_tests, NULL},
  {"random trees and texts", run_json_round_trip_unit_tests, NULL},
  {"json_status_text()", run_status_unit_tests, NULL},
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
  return allocator_counter_run_groups(groups, sizeof(groups) / sizeof(groups[0]));
}
