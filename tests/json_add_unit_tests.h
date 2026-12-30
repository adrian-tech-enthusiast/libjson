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
 * @file json_add_unit_tests.h
 * @brief The tests of json_array_add() and json_object_add().
 */

#ifndef JSON_ADD_UNIT_TESTS_H
#define JSON_ADD_UNIT_TESTS_H

/**
 * Test adding: what is accepted, what is refused, and that a refused tree stays as it was.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_json_add_unit_tests(void);

#endif // JSON_ADD_UNIT_TESTS_H
