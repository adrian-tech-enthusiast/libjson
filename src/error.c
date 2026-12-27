/**
 * @file error.c
 * @brief Write down why a text or a file was refused, and make a message of it.
 */

#include <stdio.h>
#include <strutils.h>
#include "error.h"

/**
 * Tell whether snprintf() has cut a text, and take away what is left of a cut letter.
 *
 * @param char *text
 *   What snprintf() wrote.
 * @param size_t size
 *   The number of bytes that it had.
 * @param int length
 *   What it returned: the length of the whole text.
 *
 * @return int
 *   1 when the text is cut; otherwise 0.
 */
static int end_cut_text(char *text, size_t size, int length) {
  if ((size_t)length < size) {
    return 0;
  }

  // With a size of 0, snprintf() wrote nothing, and there is no place for a NUL.
  if (size > 0) {
    size_t start_length = st_text_start(text, size - 1);
    text[start_length] = '\0';
  }
  return 1;
}

/** {@inheritdoc} */
void json_internal_set_error(struct json_error *error, const char *reason, size_t line, size_t column) {
  if (error == NULL) {
    return;
  }

  error->line = line;
  error->column = column;
  int length = snprintf(error->reason, sizeof(error->reason), "%s", reason);
  (void)end_cut_text(error->reason, sizeof(error->reason), length); // A reason that is too long loses its end.
}

/** {@inheritdoc} */
void json_internal_set_error_in_text(struct json_error *error, const char *reason, const char *text, size_t position) {
  size_t line = 1;
  size_t line_start = 0;
  for (size_t i = 0; i < position; i++) {
    if (text[i] == '\n') {
      line++;
      line_start = i + 1;
    }
  }
  json_internal_set_error(error, reason, line, position - line_start + 1);
}

/** {@inheritdoc} */
int json_error_text(const struct json_error *error, char *text, size_t size) {
  if (error == NULL || text == NULL) {
    return 1;
  }

  int length = 0;
  if (error->line == 0) {
    length = snprintf(text, size, "%s", error->reason);
  } else {
    length = snprintf(text, size, "line %zu, column %zu: %s", error->line, error->column, error->reason);
  }
  return end_cut_text(text, size, length);
}
