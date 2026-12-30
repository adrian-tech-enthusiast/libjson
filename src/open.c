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

#include <allocator.h>
#include <filehelper.h>
#include "decode.h"
#include "error.h"

/**
 * Read a file, or say why it can't be read.
 *
 * @param const char *path
 *   The path of the file.
 * @param size_t *length_out
 *   Receives the number of its bytes, on success only.
 * @param struct json_error *error
 *   Receives the reason, only when the function gives NULL. It can be NULL.
 *
 * @return char*
 *   The contents, which the caller frees with allocator_free(). NULL when the file can't
 *   be read.
 */
static char* read_contents(const char *path, size_t *length_out, struct json_error *error) {
  char *contents = file_read(path, length_out);
  if (contents == NULL) {
    // libfile left the reason in errno.
    char reason[JSON_REASON_SIZE];
    (void)file_error_text(NULL, reason, sizeof(reason)); // A reason that is too long loses its end.
    json_internal_set_error(error, reason, 0, 0);
  }
  return contents;
}

/** {@inheritdoc} */
struct json* json_open(const char *path) {
  return json_open_with_error(path, NULL);
}

/** {@inheritdoc} */
struct json* json_open_with_error(const char *path, struct json_error *error) {
  if (path == NULL) {
    json_internal_set_error(error, "there is no path", 0, 0);
    return NULL;
  }

  size_t length = 0;
  char *text = read_contents(path, &length, error);
  if (text == NULL) {
    return NULL;
  }
  struct json *tree = json_internal_decode_text(text, length, error);
  allocator_free(text);
  return tree;
}
