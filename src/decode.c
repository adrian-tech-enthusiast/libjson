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

#include <stddef.h>
#include <string.h>
#include <utf8.h>
#include "../include/json_text.h"
#include "decode.h"
#include "decode_value.h"
#include "error.h"

/**
 * Decode a whole text: one value, with white space around it or none.
 *
 * @param struct json_decoder *decoder
 *   The decoder, at the start of the text and without a reason.
 * @param struct json **tree_out
 *   Receives the tree, and NULL when the answer isn't JSON_OK.
 *
 * @return enum json_status
 *   JSON_OK when the text is a tree now. Otherwise why not, with the reason in the decoder, which
 *   only JSON_NO_MEMORY doesn't have.
 */
static enum json_status decode_text(struct json_decoder *decoder, struct json **tree_out) {
  *tree_out = NULL;

  // RFC 8259 lets a parser refuse the mark (section 8.1). An editor doesn't show it, so the
  // usual reason would point at a right character.
  size_t length = (size_t)(decoder->end - decoder->position);
  if (utf8_measure_byte_order_mark(decoder->position, length) > 0) {
    return json_internal_refuse(decoder, decoder->position, "a byte order mark stands before the JSON text");
  }

  enum json_status status = json_internal_decode_value(decoder, tree_out);
  if (status != JSON_OK) {
    return status;
  }

  // Anything behind the value means that the text holds more than one, or that it is damaged.
  if (decoder->position != decoder->end) {
    json_destroy(tree_out);
    return json_internal_refuse(decoder, decoder->position, "nothing may follow the value");
  }
  return JSON_OK;
}

/** {@inheritdoc} */
struct json* json_internal_decode_text(const char *text, size_t length, struct json_error *error) {
  struct json_decoder decoder = {.position = text, .end = &text[length], .reason = NULL};
  struct json *tree = NULL;
  enum json_status status = decode_text(&decoder, &tree);
  if (status == JSON_OK) {
    json_internal_clear_error(error);
  } else if (status == JSON_NO_MEMORY) {
    json_internal_set_error(error, status, "the memory is missing");
  } else {
    size_t position = (size_t)(decoder.position - text);
    json_internal_set_error_in_text(error, status, decoder.reason, text, position);
  }
  return tree;
}

/** {@inheritdoc} */
struct json* json_decode(const char *text, struct json_error *error) {
  if (text == NULL) {
    json_internal_set_error(error, JSON_BAD_ARGUMENT, "there is no text");
    return NULL;
  }

  size_t length = strlen(text);
  return json_internal_decode_text(text, length, error);
}
