/**
 * @file open.c
 * @brief Read a file, and decode its text.
 */

#include <string.h>
#include <allocator.h>
#include <filehelper.h>
#include "error.h"

/**
 * What the decoder finds in the place of a zero byte: another control character, which
 * JSON allows nowhere either.
 */
#define ZERO_BYTE_MARK '\x01'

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

/**
 * Name the zero byte as the reason, when the decoder stopped there.
 *
 * A file that is wrong before its zero byte keeps the reason that it has.
 *
 * @param struct json_error *error
 *   The reason of the decoder, or NULL when the caller doesn't want it.
 * @param const char *text
 *   The text of the file.
 * @param size_t position
 *   The place of the zero byte in the text, from 0.
 */
static void name_zero_byte(struct json_error *error, const char *text, size_t position) {
  if (error == NULL) {
    return;
  }

  struct json_error zero_byte;
  json_internal_set_error_in_text(&zero_byte, "JSON has no zero byte", text, position);
  if (error->line == zero_byte.line && error->column == zero_byte.column) {
    *error = zero_byte;
  }
}

/**
 * Decode the text of a file that has a zero byte. It is always refused.
 *
 * @param char *text
 *   The text. A mark takes the place of its zero byte.
 * @param size_t position
 *   The place of the first zero byte in the text, from 0.
 * @param struct json_error *error
 *   Receives the reason. It can be NULL.
 *
 * @return struct json*
 *   NULL, as json_decode_with_error() gives it.
 */
static struct json* decode_with_zero_byte(char *text, size_t position, struct json_error *error) {
  // The decoder would take the zero byte for the end of the text. With the mark there, it
  // stops at this place, or before it when the text is wrong earlier.
  text[position] = ZERO_BYTE_MARK;
  struct json *tree = json_decode_with_error(text, error);
  name_zero_byte(error, text, position);
  return tree;
}

/** {@inheritdoc} */
struct json* json_open(const char *path) {
  return json_open_with_error(path, NULL);
}

/** {@inheritdoc} */
struct json* json_open_with_error(const char *path, struct json_error *error) {
  size_t length = 0;
  char *text = read_contents(path, &length, error);
  if (text == NULL) {
    return NULL;
  }

  struct json *tree = NULL;
  const char *zero_byte = memchr(text, '\0', length);
  if (zero_byte == NULL) {
    tree = json_decode_with_error(text, error);
  } else {
    size_t position = (size_t)(zero_byte - text);
    tree = decode_with_zero_byte(text, position, error);
  }
  allocator_free(text);
  return tree;
}
