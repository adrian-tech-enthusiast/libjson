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
 * @file error.c
 * @brief Write down why a text or a file was refused, and make a message of it.
 */

#include <stdint.h>
#include <stdio.h>
#include <strutils.h>
#include "error.h"

/** {@inheritdoc} */
void json_internal_set_error(struct json_error *error, const char *reason, size_t line, size_t column) {
  if (error == NULL) {
    return;
  }

  error->line = line;
  error->column = column;

  // It fits: a reason is a short text of the library, or one that libfile wrote into a room
  // of the same size.
  (void)st_copy_start(reason, SIZE_MAX, error->reason, sizeof(error->reason));
}

/** {@inheritdoc} */
void json_internal_set_error_in_text(struct json_error *error, const char *reason, const char *text, size_t position) {
  if (error == NULL) {
    return;
  }

  size_t line = 1;
  size_t line_start = 0;
  for (size_t i = 0; i < position; i++) {
    if (text[i] == '\n') {
      line++;
      line_start = i + 1;
    }
  }
  json_internal_set_error(error, reason, line, position - line_start + 1);
}

/** {@inheritdoc} */
int json_error_text(const struct json_error *error, char *text, size_t size) {
  if (error == NULL || text == NULL) {
    return 1;
  }

  int length = 0;
  if (error->line == 0) {
    length = snprintf(text, size, "%s", error->reason);
  } else {
    length = snprintf(text, size, "line %zu, column %zu: %s", error->line, error->column, error->reason);
  }
  return st_end_cut_text(text, size, length);
}
