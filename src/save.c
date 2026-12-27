/**
 * @file save.c
 * @brief Write a tree to a file.
 */

#include <errno.h>
#include <allocator.h>
#include <filehelper.h>
#include "../include/json.h"

/** {@inheritdoc} */
int json_save(const struct json *node, const char *path) {
  char *text = json_encode(node);
  if (text == NULL) {
    return 1;
  }

  int status = file_replace_contents(path, text, FILE_SYNCED);
  // Freeing the text can change errno, and the reason of the write is there.
  int reason = errno;
  allocator_free(text);
  errno = reason;
  return status;
}
