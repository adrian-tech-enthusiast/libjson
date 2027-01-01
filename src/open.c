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
#include <stdio.h>
#include <allocator.h>
#include <file.h>
#include "../include/json_file.h"
#include "decode.h"
#include "error.h"
#include "file_error.h"

/**
 * The limit of the caller goes to libfile as it is.
 */
_Static_assert(JSON_NO_LIMIT == FILE_NO_LIMIT, "libjson and libfile need the same value for no limit");

/**
 * Write down why there is no text of a file.
 *
 * @param struct json_error *error
 *   Receives the reason; NULL when the caller doesn't want it.
 * @param enum file_status status
 *   What libfile gave, which isn't FILE_OK.
 * @param int system_error
 *   The system's number.
 * @param size_t max_length
 *   The limit of the caller.
 */
static void set_read_error(struct json_error *error, enum file_status status, int system_error, size_t max_length) {
  if (status != FILE_TOO_LARGE) {
    json_internal_set_file_error(error, status, JSON_READ_FAILED, system_error);
    return;
  }

  // The system has refused nothing here, so its number stays 0.
  char reason[JSON_REASON_SIZE];
  (void)snprintf(reason, sizeof(reason), "the file has more than %zu bytes", max_length); // It always fits.
  json_internal_set_error(error, JSON_TOO_LARGE, reason);
}

/** {@inheritdoc} */
struct json* json_open(const char *path, size_t max_length, struct json_error *error) {
  if (path == NULL || max_length == 0) {
    json_internal_set_error(error, JSON_BAD_ARGUMENT, (path == NULL) ? "there is no path" : "a limit of 0 bytes takes no file");
    return NULL;
  }

  char *text = NULL;
  size_t length = 0;
  int system_error = 0;
  enum file_status status = file_read(path, max_length, &text, &length, &system_error);
  if (status != FILE_OK) {
    set_read_error(error, status, system_error, max_length);
    return NULL;
  }
  struct json *tree = json_internal_decode_text(text, length, error);
  allocator_free(text);
  return tree;
}
