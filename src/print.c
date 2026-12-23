#include <stdio.h>
#include <stdlib.h>
#include "print.h"

/** {@inheritdoc} */
void json_object_print(struct json *object) {
  // Encode the JSON object.
  char *json_string = json_encode(object);
  if (json_string == NULL) {
    printf("Failed to encode JSON.\n");
    return;
  }
  // Print the text as it is: json_encode() writes no spaces between the values.
  printf("Encode JSON: %s\n", json_string);
  // Free the JSON string.
  free(json_string);
}
