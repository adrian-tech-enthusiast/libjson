#include <string.h>
#include <allocator.h>
#include <filehelper.h>
#include "error.h"

/**
 * What the decoder finds in the place of a zero byte: another control character,
 * which JSON allows nowhere either.
 */
#define ZERO_BYTE_MARK '\x01'

/**
 * Names the zero byte as the reason, when the decoder stopped there.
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
  json_set_error_in_text(&zero_byte, "JSON has no zero byte", text, position);
  if (error->line == zero_byte.line && error->column == zero_byte.column) {
    *error = zero_byte;
  }
}

/** {@inheritdoc} */
struct json *json_open(const char *filepath) {
  return json_open_with_error(filepath, NULL);
}

/** {@inheritdoc} */
struct json *json_open_with_error(const char *filepath, struct json_error *error) {
  size_t length = 0;
  char *json_string = file_read(filepath, &length);
  if (json_string == NULL) {
    // libfile left the reason in errno.
    char reason[JSON_REASON_SIZE];
    (void)file_error_text(NULL, reason, sizeof(reason));
    json_set_error(error, reason, 0, 0);
    return NULL;
  }
  // The decoder takes the first zero byte for the end of the text. With the mark
  // there, it stops at this place, or before it when the text is wrong earlier.
  char *zero_byte = memchr(json_string, '\0', length);
  if (zero_byte != NULL) {
    *zero_byte = ZERO_BYTE_MARK;
  }
  struct json *json_object = json_decode_with_error(json_string, error);
  if (zero_byte != NULL) {
    name_zero_byte(error, json_string, (size_t)(zero_byte - json_string));
  }
  allocator_free(json_string);
  return json_object;
}
