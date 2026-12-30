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
 * @file json_encode_unit_tests.h
 * @brief The tests of json_encode().
 */

#ifndef JSON_ENCODE_UNIT_TESTS_H
#define JSON_ENCODE_UNIT_TESTS_H

/**
 * Test the texts of trees, of numbers and of nodes inside a tree.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_json_encode_unit_tests(void);

#endif // JSON_ENCODE_UNIT_TESTS_H
