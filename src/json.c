/**
 * @file json.c
 * @brief Convert a text into a tree, and a tree into a text.
 */

#include <errno.h>
#include <strutils.h>
#include "decoder.h"
#include "encoder.h"
#include "error.h"

/**
 * The room that a text begins with. It grows with the text.
 */
#define FIRST_TEXT_SIZE 100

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

/** {@inheritdoc} */
char* json_encode(const struct json *node) {
  if (node == NULL) {
    errno = EINVAL;
    return NULL;
  }

  struct st_buffer *buffer = st_buffer_create(FIRST_TEXT_SIZE);
  int status = json_internal_encode_node(buffer, node, 0);
  // Without memory it gives NULL, also when there was none for the buffer itself.
  char *text = (status == 0) ? st_buffer_take_text(buffer) : NULL;
  st_buffer_destroy(buffer);
  if (text == NULL) {
    errno = (status == 0) ? ENOMEM : EINVAL;
  }
  return text;
}
