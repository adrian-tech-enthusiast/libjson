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
 * @file outcome_checks.c
 * @brief What a call that reads a member gave, and the check of it.
 */

#include <stdbool.h>
#include <stddef.h>
#include <test.h>
#include "outcome_checks.h"

/** {@inheritdoc} */
struct outcome prepare_outcome(void) {
  struct outcome outcome = {.status = JSON_NO_MEMORY, .error = {.status = JSON_NO_MEMORY, .line = 7, .column = 7, .system_error = 7, .reason = "as before"}};
  return outcome;
}

/** {@inheritdoc} */
size_t check_outcome(const char *name, const struct outcome *outcome, enum json_status status, const char *reason) {
  const struct json_error *error = &outcome->error;
  bool is_right = (outcome->status == status && error->status == status);
  size_t failure_count = unit_test_report(name, "it has its status, and the error has the same", is_right);
  failure_count += unit_test_report(name, "the error has no place, and no number of the system", error->line + error->column == 0 && error->system_error == 0);
  return failure_count + unit_test_text(name, error->reason, reason);
}
