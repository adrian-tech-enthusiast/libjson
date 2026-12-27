/**
 * @file decode.c
 * @brief Read a JSON text into a tree, and say why and where it is refused. encode.c goes the
 *   other way.
 */

#include "../include/json.h"
#include "decode_value.h"
#include "error.h"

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

  struct json_decoder decoder = {.position = text, .reason = NULL};
  struct json *tree = json_internal_decode_text(&decoder);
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
