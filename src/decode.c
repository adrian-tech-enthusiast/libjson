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
 * @file decode.c
 * @brief Read a JSON text into a tree, and say why and where it is refused. encode.c goes the
 *   other way.
 */

#include <string.h>
#include <strutils.h>
#include "decode.h"
#include "decode_value.h"
#include "error.h"

/**
 * Decode a whole text: one value, with white space around it or none.
 *
 * @param struct json_decoder *decoder
 *   The decoder, at the start of the text and without a reason.
 *
 * @return struct json*
 *   The tree. NULL when the text is refused, with the reason in the decoder, or
 *   when the memory is missing.
 */
static struct json* decode_text(struct json_decoder *decoder) {
  // RFC 8259 lets a parser refuse the mark (section 8.1). An editor doesn't show it, so the
  // usual reason would point at a right character.
  size_t length = (size_t)(decoder->end - decoder->position);
  if (st_byte_order_mark_length(decoder->position, length) > 0) {
    json_internal_refuse(decoder, decoder->position, "a byte order mark stands before the JSON text");
    return NULL;
  }

  struct json *tree = json_internal_decode_value(decoder);
  if (tree == NULL) {
    return NULL;
  }

  // Anything behind the value means that the text holds more than one, or that it is damaged.
  if (decoder->position != decoder->end) {
    json_internal_refuse(decoder, decoder->position, "nothing may follow the value");
    json_destroy(tree);
    return NULL;
  }
  return tree;
}

/** {@inheritdoc} */
struct json* json_internal_decode_text(const char *text, size_t length, struct json_error *error) {
  struct json_decoder decoder = {.position = text, .end = &text[length], .reason = NULL};
  struct json *tree = decode_text(&decoder);
  if (tree != NULL) {
    return tree;
  }

  if (decoder.reason == NULL) {
    json_internal_set_error(error, "the memory is missing", 0, 0);
  } else {
    size_t position = (size_t)(decoder.position - text);
    json_internal_set_error_in_text(error, decoder.reason, text, position);
  }
  return NULL;
}

/** {@inheritdoc} */
struct json* json_decode(const char *text) {
  return json_decode_with_error(text, NULL);
}

/** {@inheritdoc} */
struct json* json_decode_with_error(const char *text, struct json_error *error) {
  if (text == NULL) {
    json_internal_set_error(error, "there is no text", 0, 0);
    return NULL;
  }

  size_t length = strlen(text);
  return json_internal_decode_text(text, length, error);
}
