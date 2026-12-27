/**
 * @file error.c
 * @brief Write down why a text or a file was refused, and make a message of it.
 */

#include <stdio.h>
#include "error.h"

/** {@inheritdoc} */
void json_set_error(struct json_error *error, const char *reason, size_t line, size_t column) {
  if (error == NULL) {
    return;
  }

  error->line = line;
  error->column = column;
  (void)snprintf(error->reason, sizeof(error->reason), "%s", reason); // A reason that is too long loses its end.
}

/** {@inheritdoc} */
void json_set_error_in_text(struct json_error *error, const char *reason, const char *text, size_t position) {
  size_t line = 1;
  size_t line_start = 0;
  for (size_t i = 0; i < position; i++) {
    if (text[i] == '\n') {
      line++;
      line_start = i + 1;
    }
  }
  json_set_error(error, reason, line, position - line_start + 1);
}

/** {@inheritdoc} */
int json_error_text(const struct json_error *error, char *text, size_t size) {
  if (error == NULL || text == NULL) {
    return 1;
  }

  // snprintf() writes as much as there is room for, nothing when the size is 0, and gives
  // the length of the whole text.
  int length = 0;
  if (error->line == 0) {
    length = snprintf(text, size, "%s", error->reason);
  } else {
    length = snprintf(text, size, "line %zu, column %zu: %s", error->line, error->column, error->reason);
  }
  return (size_t)length >= size;
}
