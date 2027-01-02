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
 * @file status_unit_tests.c
 * @brief The tests of json_status_text().
 */

#include <stddef.h>
#include <test.h>
#include "../include/json_status_codes.h"
#include "status_unit_tests.h"

/**
 * A status and its sentence.
 */
struct status_case {

  /**
   * The name of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The status.
   *
   * @var enum json_status status.
   */
  enum json_status status;

  /**
   * The sentence that it should have.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Every status, and numbers that are none.
 */
static const struct status_case status_cases[] = {
  {"the sentence of JSON_OK", JSON_OK, "It worked."},
  {"the sentence of JSON_BAD_ARGUMENT", JSON_BAD_ARGUMENT, "The call is wrong: something that it needs is NULL, or a limit or a count makes no sense."},
  {"the sentence of JSON_NO_MEMORY", JSON_NO_MEMORY, "There is not enough memory."},
  {"the sentence of JSON_NOT_FINITE", JSON_NOT_FINITE, "A number is NaN or infinite, and JSON has neither."},
  {"the sentence of JSON_TOO_LARGE", JSON_TOO_LARGE, "Something is above a limit."},
  {"the sentence of JSON_WRONG_FORM", JSON_WRONG_FORM, "The text isn't JSON."},
  {"the sentence of JSON_READ_FAILED", JSON_READ_FAILED, "The system couldn't read the file."},
  {"the sentence of JSON_WRITE_FAILED", JSON_WRITE_FAILED, "The system couldn't write the file."},
  {"the sentence of JSON_WRONG_TYPE", JSON_WRONG_TYPE, "The value has another type."},
  {"the sentence of JSON_NOT_WHOLE", JSON_NOT_WHOLE, "The number has decimals, and a whole one is needed."},
  {"the sentence of JSON_TOO_SMALL", JSON_TOO_SMALL, "Something is below a limit."},
  {"the sentence of JSON_MEMBER_MISSING", JSON_MEMBER_MISSING, "The object has no member with this name."},
  {"the sentence of JSON_MEMBER_UNKNOWN", JSON_MEMBER_UNKNOWN, "The object has a member with an unknown name."},
  {"the sentence of JSON_MEMBER_TWICE", JSON_MEMBER_TWICE, "The object has two members with one name."},
  {"the sentence of JSON_NAME_NOT_SYNCED", JSON_NAME_NOT_SYNCED, "The file is written, and its name may not be on the disk."},
  {"the sentence of -1", (enum json_status)-1, "This number is no status of libjson."},
  {"the sentence of the number behind the last status", (enum json_status)(JSON_NAME_NOT_SYNCED + 1), "This number is no status of libjson."},
};

/** {@inheritdoc} */
size_t run_status_unit_tests(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(status_cases) / sizeof(status_cases[0]); i++) {
    const char *text = json_status_text(status_cases[i].status);
    failure_count += unit_test_text(status_cases[i].name, text, status_cases[i].expected);
  }
  return failure_count;
}
