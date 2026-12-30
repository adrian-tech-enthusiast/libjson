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
 * @file json_round_trip_unit_tests.h
 * @brief The tests with random trees and random texts.
 */

#ifndef JSON_ROUND_TRIP_UNIT_TESTS_H
#define JSON_ROUND_TRIP_UNIT_TESTS_H

/**
 * Test that random trees are the same after they were written and read.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_json_round_trip_unit_tests(void);

#endif // JSON_ROUND_TRIP_UNIT_TESTS_H
