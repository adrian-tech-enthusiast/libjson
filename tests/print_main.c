#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "../include/json.h"
#include "../src/print.h"

/**
 * Prints a tree with json_object_print(). The shared checks compare the lines
 * with tests/expected/print.txt.
 *
 * @return int
 *   EXIT_SUCCESS when the trees could be made, otherwise EXIT_FAILURE.
 */
int main(void) {
  struct json *document = json_decode("{ \"text\": \"two words here\", \"list\": [1, \" a\\tb \"] }");
  struct json *no_json = json_number(NAN);
  if (document == NULL || no_json == NULL) {
    printf("The trees could not be made.\n");
    return EXIT_FAILURE;
  }
  json_object_print(document);
  json_object_print(no_json);
  json_destroy(document);
  json_destroy(no_json);
  return EXIT_SUCCESS;
}
