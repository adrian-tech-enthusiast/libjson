#include <errno.h>
#include <allocator.h>
#include <filehelper.h>
#include "../include/json.h"

/** {@inheritdoc} */
int json_save(struct json *json_object, const char *filepath) {
  char *json_string = json_encode(json_object);
  if (json_string == NULL) {
    return 1;
  }
  const int write_status = file_put_contents(filepath, json_string);
  // Freeing the text can change errno, and the reason of the write is there.
  const int reason = errno;
  allocator_free(json_string);
  errno = reason;
  return (write_status == WRITE_SUCCESS) ? 0 : 1;
}
