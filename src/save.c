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

#include <allocator.h>
#include <filehelper.h>
#include "../include/json_file.h"
#include "../include/json_text.h"
#include "file_error.h"

/** {@inheritdoc} */
enum json_status json_save(const struct json *node, const char *path) {
  struct json_error error;
  char *text = json_encode(node, &error);
  if (text == NULL) {
    return error.status;
  }

  enum file_status status = file_put_contents(path, text, FILE_SYNCED, NULL);
  allocator_free(text);
  return json_internal_translate_file_status(status, JSON_WRITE_FAILED);
}
