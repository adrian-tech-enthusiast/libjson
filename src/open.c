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
#include <file.h>
#include "../include/json_file.h"
#include "decode.h"
#include "error.h"
#include "file_error.h"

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
    json_internal_set_file_error(error, status, JSON_READ_FAILED, system_error);
    return NULL;
  }
  struct json *tree = json_internal_decode_text(text, length, error);
  allocator_free(text);
  return tree;
}
