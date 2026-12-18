#include <stdlib.h>
#include <string.h>
#include "copy.h"

/**
 * {@inheritdoc}
 */
char *json_copy_string(const char *string) {
  // Measure the string.
  size_t length = strlen(string);
  // Allocate the copy, with room for the terminator.
  size_t size = length + 1;
  char *copy = (char *)malloc(size);
  if (copy == NULL) {
    return NULL;
  }
  // Copy the text and its terminator.
  memcpy(copy, string, size);
  // Return the copy.
  return copy;
}
