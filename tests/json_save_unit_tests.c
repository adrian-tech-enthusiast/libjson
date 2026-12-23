#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <allocator.h>
#include <filehelper.h>
#include "../include/json.h"
#include "json_save_unit_tests.h"

/**
 * The file the success test saves the JSON object into; build/ is the
 * repository's output directory, and the test app runs from the
 * repository root.
 */
static const char *save_file_path = "build/json_save_unit_tests.json";

/**
 * The file the failure test saves into; its directory does not exist, so
 * the write fails.
 */
static const char *missing_dir_file_path = "build/json_save_unit_tests_missing_dir/output.json";

/**
 * The file the unencodable-object test saves into; the save must fail before
 * it writes, so no file may exist at this path.
 */
static const char *unencodable_file_path = "build/json_save_unit_tests_unencodable.json";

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
  struct json *name_member = json_object_string("name", "John");
  int refused_count = json_push(object, name_member);
  struct json *age_member = json_object_number("age", 30);
  refused_count += json_push(object, age_member);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }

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
    allocator_free(saved);
    json_destroy(object);
    return EXIT_FAILURE;
  }

  // Remove the test file; it is an output of the test run.
  remove(save_file_path);

  // Clean up allocated memory.
  allocator_free(saved);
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
  struct json *name_member = json_object_string("name", "John");
  int refused_count = json_push(object, name_member);
  struct json *age_member = json_object_number("age", 30);
  refused_count += json_push(object, age_member);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }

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
 * Check json_save's encode-failure path: saving a tree that holds a number
 * JSON has no text for reports the write failure and writes no file.
 *
 * JSON has no NaN (RFC 8259, section 6): the encode refuses a number
 * holding one, so the save must fail on the encode and must not write the
 * file. The check builds {"x": NAN}, saves it, and requires the failure
 * return and no file at the path.
 *
 * @return int
 *   EXIT_SUCCESS if json_save reports the failure and writes no file,
 *   otherwise EXIT_FAILURE.
 */
static int check_save_of_an_unencodable_object(void) {
  // Build the object to save: {"x": NAN}.
  struct json *object = json_empty_object();
  if (object == NULL) {
    fprintf(stderr, "Failed to create JSON object.\n");
    return EXIT_FAILURE;
  }
  // Add the member whose number the encode refuses.
  struct json *member = json_object_number("x", NAN);
  if (member == NULL) {
    fprintf(stderr, "Failed to create the JSON member holding NaN.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  int refused_count = json_push(object, member);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }

  // Save the object; the save must fail, because the encode refuses the NaN.
  if (json_save(object, unencodable_file_path) != WRITE_FAILURE) {
    fprintf(stderr, "Saving the object with a NaN member did not report a write failure.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }

  // The failed save must not write the file: remove() succeeds when it
  // removes a file, and fails when there is no file to remove, so a success
  // here means the failed save wrote the file.
  if (remove(unencodable_file_path) == 0) {
    fprintf(stderr, "The failed save wrote the file '%s'.\n", unencodable_file_path);
    remove(unencodable_file_path);
    json_destroy(object);
    return EXIT_FAILURE;
  }

  // Clean up allocated memory.
  json_destroy(object);

  // Print results.
  printf("Saving the object with a NaN member reported the write failure and wrote no file.\n");
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_json_save_unit_tests(void) {
  if (check_save_to_file() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_save_failure() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_save_of_an_unencodable_object() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
