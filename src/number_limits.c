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
 * @file number_limits.c
 * @brief Tell whether a number is one that a call takes.
 */

#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <num_check.h>
#include "../include/json_members.h"
#include "number_limits.h"

/** {@inheritdoc} */
struct number_limits json_internal_size_limits(size_t minimum, size_t maximum) {
  size_t largest = (maximum < JSON_LARGEST_WHOLE) ? maximum : (size_t)JSON_LARGEST_WHOLE;
  return (struct number_limits){.minimum = (double)minimum, .maximum = (double)largest, .is_whole = true};
}

/** {@inheritdoc} */
enum json_status json_internal_look_at_number(double number, const struct number_limits *limits) {
  if (limits->is_whole && !isinf(number) && !num_is_whole(number)) {
    return JSON_NOT_WHOLE;
  }
  if (isnan(number)) {
    return JSON_NOT_FINITE;
  }
  if (number < limits->minimum) {
    return JSON_TOO_SMALL;
  }
  return (number > limits->maximum) ? JSON_TOO_LARGE : JSON_OK;
}
