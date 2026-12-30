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
 * @file json_destroy_unit_tests.h
 * @brief The tests of json_detach() and json_destroy().
 */

#ifndef JSON_DESTROY_UNIT_TESTS_H
#define JSON_DESTROY_UNIT_TESTS_H

/**
 * Test taking nodes out of a tree and freeing them, from every side.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_json_destroy_unit_tests(void);

#endif // JSON_DESTROY_UNIT_TESTS_H
