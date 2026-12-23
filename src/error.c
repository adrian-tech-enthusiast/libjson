#include <stdio.h>
#include <string.h>
#include "error.h"

/**
 * Copies a text as far as there is room for it.
 *
 * @param const char *text
 *   The text.
 * @param char *copy
 *   Receives the text or its beginning, always with a closing NUL.
 * @param size_t size
 *   The number of bytes at copy, at least 1.
 *
 * @return int
 *   0 when the whole text is copied, or 1 when its end is missing.
 */
static int copy_text(const char *text, char *copy, size_t size) {
  const size_t length = strlen(text);
  const size_t copied_length = (length < size) ? length : size - 1;
  memcpy(copy, text, copied_length);
  copy[copied_length] = '\0';
  return (copied_length == length) ? 0 : 1;
}

/** {@inheritdoc} */
void json_set_error(struct json_error *error, const char *reason, size_t line, size_t column) {
  if (error == NULL) {
    return;
  }
  error->line = line;
  error->column = column;
  // A reason that is too long loses its end.
  (void)copy_text(reason, error->reason, sizeof(error->reason));
}

/** {@inheritdoc} */
int json_error_text(const struct json_error *error, char *text, size_t size) {
  if (error == NULL || text == NULL || size == 0) {
    return 1;
  }
  if (error->line == 0) {
    return copy_text(error->reason, text, size);
  }
  // The whole text always fits here: two numbers of 20 digits, the words between
  // them, and the reason.
  char whole_text[JSON_ERROR_TEXT_SIZE];
  (void)snprintf(whole_text, sizeof(whole_text), "line %zu, column %zu: %s", error->line, error->column, error->reason);
  return copy_text(whole_text, text, size);
}
