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
 * @file encode.c
 * @brief Write a tree as a JSON text. decode.c goes the other way.
 */

#include <errno.h>
#include <strutils.h>
#include "../include/json.h"
#include "encode_value.h"

/**
 * The room that a text begins with. It grows with the text.
 */
#define FIRST_TEXT_SIZE 100

/** {@inheritdoc} */
char* json_encode(const struct json *node) {
  if (node == NULL) {
    errno = EINVAL;
    return NULL;
  }

  struct st_buffer *buffer = st_buffer_create(FIRST_TEXT_SIZE);
  int status = json_internal_encode_value(buffer, node, 0);

  // Without memory it gives NULL, also when there was none for the buffer itself.
  char *text = (status == 0) ? st_buffer_take_text(buffer) : NULL;
  st_buffer_destroy(buffer);
  if (text == NULL) {
    errno = (status == 0) ? ENOMEM : EINVAL;
  }
  return text;
}
