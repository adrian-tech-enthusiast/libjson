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
#include "../include/json.h"

/** {@inheritdoc} */
int json_save(const struct json *node, const char *path) {
  char *text = json_encode(node);
  if (text == NULL) {
    return 1;
  }

  int status = file_replace_contents(path, text, FILE_SYNCED);
  allocator_free(text);
  return status;
}
