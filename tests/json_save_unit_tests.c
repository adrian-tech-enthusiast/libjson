#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <filehelper.h>
#include "../include/json.h"
#include "../src/save.h"
#include "json_save_unit_tests.h"

// The file the success test saves the JSON object into; build/ is the
// repository's output directory, and the test app runs from the
// repository root.
static const char *save_file_path = "build/json_save_unit_tests.json";

// The file the failure test saves into; its directory does not exist, so
// the write fails.
static const char *missing_dir_file_path = "build/json_save_unit_tests_missing_dir/output.json";

/**
 * Check json_save's success path: the object is saved to the file, and
 * the file holds the object's JSON encoding.
 *
 * @return int
 *   EXIT_SUCCESS if the save succeeds and the file holds the encoding,
 *   otherwise EXIT_FAILURE.
 */
static int check_save_to_file(void) {
  // Build the object to save: {"name":"John","age":30}.
  struct json *object = json_empty_object();
  if (object == NULL) {
    fprintf(stderr, "Failed to create JSON object.\n");
    return EXIT_FAILURE;
  }
  // Add properties to the object.
  json_push(object, json_object_string("name", "John"));
  json_push(object, json_object_number("age", 30));

  // The file must hold the object's JSON encoding.
  char expected[] = "{\"name\":\"John\",\"age\":30}";

  // Save the object; the write must succeed.
  if (json_save(object, save_file_path) != WRITE_SUCCESS) {
    fprintf(stderr, "Failed to save the JSON object to '%s'.\n", save_file_path);
    json_destroy(object);
    return EXIT_FAILURE;
  }

  // Read the file back.
  char *saved = file_get_contents(save_file_path);
  if (saved == NULL) {
    fprintf(stderr, "Failed to read back the saved file '%s'.\n", save_file_path);
    json_destroy(object);
    return EXIT_FAILURE;
  }

  // Compare the file content with the expected encoding.
  if (strcmp(saved, expected) != 0) {
    fprintf(stderr, "The saved JSON '%s' does not match expected '%s'.\n", saved, expected);
    free(saved);
    json_destroy(object);
    return EXIT_FAILURE;
  }

  // Remove the test file; it is an output of the test run.
  remove(save_file_path);

  // Clean up allocated memory.
  free(saved);
  json_destroy(object);

  // Print results.
  printf("Saved the JSON object to '%s' and read the encoding back.\n", save_file_path);
  return EXIT_SUCCESS;
}

/**
 * Check json_save's failure path: saving to a path under a directory
 * that does not exist reports the write failure.
 *
 * @return int
 *   EXIT_SUCCESS if json_save reports the failure, otherwise
 *   EXIT_FAILURE.
 */
static int check_save_failure(void) {
  // Build the object to save: {"name":"John","age":30}.
  struct json *object = json_empty_object();
  if (object == NULL) {
    fprintf(stderr, "Failed to create JSON object.\n");
    return EXIT_FAILURE;
  }
  // Add properties to the object.
  json_push(object, json_object_string("name", "John"));
  json_push(object, json_object_number("age", 30));

  // Save to the missing directory; the write must fail.
  if (json_save(object, missing_dir_file_path) != WRITE_FAILURE) {
    fprintf(stderr, "Saving to '%s' did not report a write failure.\n", missing_dir_file_path);
    json_destroy(object);
    return EXIT_FAILURE;
  }

  // Clean up allocated memory.
  json_destroy(object);

  // Print results.
  printf("Saving to a missing directory reported the write failure.\n");
  return EXIT_SUCCESS;
}

/**
 * {@inheritdoc}
 */
int run_json_save_unit_tests(void) {
  if (check_save_to_file() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_save_failure() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
