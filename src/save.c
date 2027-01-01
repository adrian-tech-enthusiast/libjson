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
 * @file save.c
 * @brief Write a tree to a file.
 */

#include <stddef.h>
#include <allocator.h>
#include <file.h>
#include "../include/json_file.h"
#include "../include/json_text.h"
#include "error.h"
#include "file_error.h"

/** {@inheritdoc} */
enum json_status json_save(const struct json *node, const char *path, struct json_error *error) {
  // The caller may not want the error, and its status is the answer here.
  struct json_error own_error;
  struct json_error *result = (error != NULL) ? error : &own_error;
  if (path == NULL) {
    json_internal_set_error(result, JSON_BAD_ARGUMENT, "there is no path");
    return result->status;
  }

  // It writes JSON_OK when there is a text.
  char *text = json_encode(node, result);
  if (text == NULL) {
    return result->status;
  }

  int system_error = 0;
  enum file_status status = file_put_contents(path, text, FILE_SYNCED, &system_error);
  allocator_free(text);
  if (status != FILE_OK) {
    json_internal_set_file_error(result, status, JSON_WRITE_FAILED, system_error);
  }
  return result->status;
}
