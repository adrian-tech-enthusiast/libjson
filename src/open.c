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
 * @file open.c
 * @brief Read a file, and decode its text.
 */

#include <stddef.h>
#include <allocator.h>
#include <filehelper.h>
#include "../include/json_file.h"
#include "decode.h"
#include "error.h"
#include "file_error.h"

/**
 * Write down why libfile could not read a file.
 *
 * @param struct json_error *error
 *   Receives the reason; NULL when the caller doesn't want it.
 * @param enum file_status file_status
 *   What libfile gave.
 * @param int system_error
 *   The system's number.
 */
static void set_error_of_file(struct json_error *error, enum file_status file_status, int system_error) {
  enum json_status status = json_internal_translate_file_status(file_status, JSON_READ_FAILED);
  if (status == JSON_NO_MEMORY) {
    json_internal_set_error(error, status, "the memory is missing");
    return;
  }

  // The reason of the system is in the language of the program. One that is too long loses its end.
  char reason[JSON_REASON_SIZE];
  file_error_text(file_status, system_error, NULL, reason, sizeof(reason));
  json_internal_set_error(error, status, reason);
  if (error != NULL) {
    error->system_error = system_error;
  }
}

/** {@inheritdoc} */
struct json* json_open(const char *path, struct json_error *error) {
  if (path == NULL) {
    json_internal_set_error(error, JSON_BAD_ARGUMENT, "there is no path");
    return NULL;
  }

  char *text = NULL;
  size_t length = 0;
  int system_error = 0;
  enum file_status status = file_read(path, FILE_NO_LIMIT, &text, &length, &system_error);
  if (status != FILE_OK) {
    set_error_of_file(error, status, system_error);
    return NULL;
  }
  struct json *tree = json_internal_decode_text(text, length, error);
  allocator_free(text);
  return tree;
}
