#include <allocator.h>
#include <filehelper.h>
#include "error.h"

/** {@inheritdoc} */
struct json *json_open(const char *filepath) {
  return json_open_with_error(filepath, NULL);
}

/** {@inheritdoc} */
struct json *json_open_with_error(const char *filepath, struct json_error *error) {
  char *json_string = file_get_contents(filepath);
  if (json_string == NULL) {
    // libfile left the reason in errno.
    char reason[JSON_REASON_SIZE];
    (void)file_error_text(NULL, reason, sizeof(reason));
    json_set_error(error, reason, 0, 0);
    return NULL;
  }
  struct json *json_object = json_decode_with_error(json_string, error);
  allocator_free(json_string);
  return json_object;
}
