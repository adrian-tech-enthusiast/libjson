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
 * @file number_limits.h
 * @brief Tell whether a number is one that a call takes.
 */

#ifndef NUMBER_LIMITS_H
#define NUMBER_LIMITS_H

#include <stdbool.h>
#include <stddef.h>
#include "../include/json_status_codes.h"

/**
 * What a call asks of a number.
 */
struct number_limits {

  /**
   * The least value.
   *
   * @var double minimum.
   */
  double minimum;

  /**
   * The largest value.
   *
   * @var double maximum.
   */
  double maximum;

  /**
   * Whether the number may have no decimals.
   *
   * @var bool is_whole.
   */
  bool is_whole;
};

/**
 * Make the limits of a size. A double holds every whole number only up to JSON_LARGEST_WHOLE, so
 * the largest value is never above it. So each number that the limits take also fits into a size_t.
 *
 * @param size_t minimum
 *   The least value.
 * @param size_t maximum
 *   The largest value. SIZE_MAX stands for no limit of the caller.
 *
 * @return struct number_limits
 *   The limits, for whole numbers.
 */
struct number_limits json_internal_size_limits(size_t minimum, size_t maximum);

/**
 * Look whether a call takes a number.
 *
 * An infinity has no decimals to complain about, so it is above or below a limit.
 *
 * @param double number
 *   The number.
 * @param const struct number_limits *limits
 *   What the call asks of it.
 *
 * @return enum json_status
 *   JSON_OK when it does. Otherwise the first of these that is true: JSON_NOT_WHOLE for a number
 *   with decimals and for NaN, where a whole one is asked for. JSON_NOT_FINITE for NaN.
 *   JSON_TOO_SMALL and JSON_TOO_LARGE for one outside of the limits.
 */
enum json_status json_internal_look_at_number(double number, const struct number_limits *limits);

#endif // NUMBER_LIMITS_H
