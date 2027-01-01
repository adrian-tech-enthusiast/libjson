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
 * @file json_check_members_unit_tests.h
 * @brief The tests of json_check_members().
 */

#ifndef JSON_CHECK_MEMBERS_UNIT_TESTS_H
#define JSON_CHECK_MEMBERS_UNIT_TESTS_H

#include <stddef.h>

/**
 * Test the members that a program doesn't know, and those that are there twice.
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_json_check_members_unit_tests(void);

#endif // JSON_CHECK_MEMBERS_UNIT_TESTS_H
