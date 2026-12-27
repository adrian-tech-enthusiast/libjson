/**
 * @file save.c
 * @brief Write a tree to a file.
 */

#include <errno.h>
#include <allocator.h>
#include <filehelper.h>
#include "../include/json.h"

/** {@inheritdoc} */
int json_save(struct json *json_object, const char *filepath) {
  char *text = json_encode(json_object);
  if (text == NULL) {
    return 1;
  }

  int write_status = file_put_contents(filepath, text);
  // Freeing the text can change errno, and the reason of the write is there.
  int reason = errno;
  allocator_free(text);
  errno = reason;
  return write_status != WRITE_SUCCESS;
}
