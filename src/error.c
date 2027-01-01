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
 * @brief Write down why a text, a tree or a file was refused, and make a message of it.
 */

#include <stdio.h>
#include <str_copy.h>
#include "error.h"

/** {@inheritdoc} */
void json_internal_clear_error(struct json_error *error) {
  json_internal_set_error(error, JSON_OK, "");
}

/** {@inheritdoc} */
void json_internal_set_error(struct json_error *error, enum json_status status, const char *reason) {
  if (error == NULL) {
    return;
  }

  error->status = status;
  error->line = 0;
  error->column = 0;
  error->system_error = 0;

  // It fits: a reason is a short text of the library, or one that was written into a room of the
  // same size.
  str_copy_text_into(reason, error->reason, sizeof(error->reason));
}

/** {@inheritdoc} */
void json_internal_set_error_in_text(struct json_error *error, enum json_status status, const char *reason, const char *text, size_t position) {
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
  json_internal_set_error(error, status, reason);
  error->line = line;
  error->column = position - line_start + 1;
}

/** {@inheritdoc} */
void json_error_text(const struct json_error *error, char text_out[static JSON_ERROR_TEXT_SIZE]) {
  if (error == NULL) {
    text_out[0] = '\0';
    return;
  }

  if (error->line == 0) {
    str_copy_text_into(error->reason, text_out, JSON_ERROR_TEXT_SIZE);
    return;
  }

  // The room is enough for the reason with two numbers of 64 bits in front.
  (void)snprintf(text_out, JSON_ERROR_TEXT_SIZE, "line %zu, column %zu: %s", error->line, error->column, error->reason);
}
