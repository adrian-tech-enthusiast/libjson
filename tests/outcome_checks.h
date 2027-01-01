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
 * @file outcome_checks.h
 * @brief What a call that reads a member gave, and the check of it.
 */

#ifndef OUTCOME_CHECKS_H
#define OUTCOME_CHECKS_H

#include <stddef.h>
#include "../include/json_status_codes.h"

/**
 * What a call gave.
 */
struct outcome {

  /**
   * The status.
   *
   * @var enum json_status status.
   */
  enum json_status status;

  /**
   * What it wrote down.
   *
   * @var struct json_error error.
   */
  struct json_error error;
};

/**
 * Prepare an outcome whose error has something of an earlier refusal.
 *
 * @return struct outcome
 *   The outcome.
 */
struct outcome prepare_outcome(void);

/**
 * Check the status and the reason of a call.
 *
 * @param const char *name
 *   The call, for the report.
 * @param const struct outcome *outcome
 *   What it gave.
 * @param enum json_status status
 *   The status that is expected.
 * @param const char *reason
 *   The reason that is expected; empty for JSON_OK.
 *
 * @return size_t
 *   The number of failures.
 */
size_t check_outcome(const char *name, const struct outcome *outcome, enum json_status status, const char *reason);

#endif // OUTCOME_CHECKS_H
