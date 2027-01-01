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
 * @file json_numbers_unit_tests.h
 * @brief The tests of the node that holds an array of numbers.
 */

#ifndef JSON_NUMBERS_UNIT_TESTS_H
#define JSON_NUMBERS_UNIT_TESTS_H

#include <stddef.h>

/**
 * Test the node that holds an array of numbers, alone and in a tree.
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_json_numbers_unit_tests(void);

#endif // JSON_NUMBERS_UNIT_TESTS_H
