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
 * @file json_refusal_unit_tests.h
 * @brief The tests of the trees that can't be written.
 */

#ifndef JSON_REFUSAL_UNIT_TESTS_H
#define JSON_REFUSAL_UNIT_TESTS_H

#include <stddef.h>

/**
 * Test what json_encode() says about a number that isn't finite, a child that an array or an object
 * could not take, and a tree that is too deep.
 *
 * @return size_t
 *   The number of failed checks.
 */
size_t run_json_refusal_unit_tests(void);

#endif // JSON_REFUSAL_UNIT_TESTS_H
