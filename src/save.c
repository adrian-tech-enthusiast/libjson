#include <stdlib.h>
#include <filehelper.h>
#include "../include/json.h"

/**
 * {@inheritdoc}
 */
int json_save(struct json* json_object, const char* filepath) {
   // Encode the JSON object.
   char* json_string = json_encode(json_object);
   if (json_string == NULL) {
      return WRITE_FAILURE;
   }
   // Save the JSON string into the given file path.
   int write_status = file_put_contents(filepath, json_string);
   // Free the encoded string: json_save owns it, and no caller ever sees it.
   free(json_string);
   // Return the status of the write.
   return write_status;
}
