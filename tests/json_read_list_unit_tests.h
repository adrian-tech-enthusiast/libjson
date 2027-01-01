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
 * @file json_read_list_unit_tests.h
 * @brief The tests of the functions that read a list of numbers.
 */

#ifndef JSON_READ_LIST_UNIT_TESTS_H
#define JSON_READ_LIST_UNIT_TESTS_H

#include <stddef.h>

/**
 * Read lists of both forms, right ones and wrong ones. A refused list leaves the numbers of the
 * program as they were.
 *
 * @return size_t
 *   The number of failures.
 */
size_t run_json_read_list_unit_tests(void);

#endif // JSON_READ_LIST_UNIT_TESTS_H
