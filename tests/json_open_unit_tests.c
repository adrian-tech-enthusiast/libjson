#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <filehelper.h>
#include "../include/json.h"
#include "../src/open.h"
#include "json_open_unit_tests.h"

// The file the check writes the invalid JSON into; build/ is the
// repository's output directory, and the test app runs from the
// repository root.
static const char *invalid_file_path = "build/json_open_unit_tests.json";

// The file the success test writes the JSON document into; build/ is the
// repository's output directory, and the test app runs from the repository
// root.
static const char *valid_file_path = "build/json_open_unit_tests_valid.json";

// The file the failure test opens; no file is ever written to it, so the
// open must fail on the missing file.
static const char *missing_file_path = "build/json_open_unit_tests_missing_file.json";

/**
 * Check that json_open of a file holding invalid JSON returns NULL.
 *
 * json_open() decodes the file content with json_decode(); a malformed
 * document makes the decode fail. The check writes the malformed document
 * {"a":1,"b"} to a file, opens it, and requires NULL back; the document
 * fails after one member is decoded, so the memory checks that run the
 * tests fail the run while any node decoded before the failure leaks, in
 * json_open as much as in json_decode. The test file is removed after the
 * check.
 *
 * @return int
 *   EXIT_SUCCESS if the open of the invalid file returns NULL, otherwise
 *   EXIT_FAILURE.
 */
static int check_json_open_of_an_invalid_file(void) {
  // The invalid document: a key with no colon and no value, the document
  // the issue reproduces the leak with.
  const char invalid_document[] = "{\"a\":1,\"b\"}";

  // Write the invalid document to the file; the write must succeed.
  if (file_put_contents(invalid_file_path, invalid_document) != WRITE_SUCCESS) {
    fprintf(stderr, "Error: failed to write the invalid file '%s'.\n", invalid_file_path);
    return EXIT_FAILURE;
  }

  // Open the file; the open must fail, because the file holds invalid JSON.
  struct json *opened = json_open(invalid_file_path);
  if (opened != NULL) {
    // The file decoded; free the tree it decoded, so the run reports the
    // failure and leaks nothing of its own.
    json_destroy(opened);
    fprintf(stderr, "Error: json_open decoded the invalid file '%s'.\n", invalid_file_path);
    remove(invalid_file_path);
    return EXIT_FAILURE;
  }

  // Remove the test file; it is an output of the test run.
  remove(invalid_file_path);

  // Print the result.
  printf("json_open of the invalid file returned NULL.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_open of a file holding valid JSON returns the decoded
 * tree.
 *
 * The check writes the document {"name":"John","age":30} to a file, opens
 * it, and requires the tree the file decodes to: the member "name" holding
 * the string "John" and the member "age" holding the number 30. The test
 * file is removed after the check.
 *
 * @return int
 *   EXIT_SUCCESS if the open returns the decoded tree, otherwise
 *   EXIT_FAILURE.
 */
static int check_json_open_of_a_valid_file(void) {
  // The valid document: an object with a string and a number member.
  const char valid_document[] = "{\"name\":\"John\",\"age\":30}";

  // Write the document to the file; the write must succeed.
  if (file_put_contents(valid_file_path, valid_document) != WRITE_SUCCESS) {
    fprintf(stderr, "Error: failed to write the valid file '%s'.\n", valid_file_path);
    return EXIT_FAILURE;
  }

  // Open the file; the open must succeed, because the file holds valid JSON.
  struct json *opened = json_open(valid_file_path);
  if (opened == NULL) {
    fprintf(stderr, "Error: json_open failed on the valid file '%s'.\n", valid_file_path);
    remove(valid_file_path);
    return EXIT_FAILURE;
  }

  // The member "name" must hold the string "John".
  struct json *name_node = json_find_node(opened, "name", '.');
  if (name_node == NULL || name_node->type != JSON_string || name_node->value == NULL) {
    fprintf(stderr, "Error: the opened document has no string member 'name'.\n");
    json_destroy(opened);
    remove(valid_file_path);
    return EXIT_FAILURE;
  }
  const char *name = (const char *)name_node->value;
  if (strcmp(name, "John") != 0) {
    fprintf(stderr, "Error: the member 'name' is '%s'; expected 'John'.\n", name);
    json_destroy(opened);
    remove(valid_file_path);
    return EXIT_FAILURE;
  }

  // The member "age" must hold the number 30.
  struct json *age_node = json_find_node(opened, "age", '.');
  if (age_node == NULL || age_node->type != JSON_number || age_node->value == NULL) {
    fprintf(stderr, "Error: the opened document has no number member 'age'.\n");
    json_destroy(opened);
    remove(valid_file_path);
    return EXIT_FAILURE;
  }
  double *age = (double *)age_node->value;
  if (*age != 30.0) {
    fprintf(stderr, "Error: the member 'age' is %lf; expected 30.\n", *age);
    json_destroy(opened);
    remove(valid_file_path);
    return EXIT_FAILURE;
  }

  // Clean up: free the tree and remove the test file; it is an output of the
  // test run.
  json_destroy(opened);
  remove(valid_file_path);

  // Print the result.
  printf("json_open of the valid file returned the decoded tree.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_open of a missing file returns NULL.
 *
 * json_open() reads the file content with file_get_contents(); a missing
 * file makes the read fail. The check opens a path no file is ever written
 * to, and requires NULL back.
 *
 * @return int
 *   EXIT_SUCCESS if the open of the missing file returns NULL, otherwise
 *   EXIT_FAILURE.
 */
static int check_json_open_of_a_missing_file(void) {
  // Open the missing file; the open must fail, because there is no file.
  struct json *opened = json_open(missing_file_path);
  if (opened != NULL) {
    // The open decoded; free the tree it decoded, so the run reports the
    // failure and leaks nothing of its own.
    json_destroy(opened);
    fprintf(stderr, "Error: json_open decoded the missing file '%s'.\n", missing_file_path);
    return EXIT_FAILURE;
  }

  // Print the result.
  printf("json_open of the missing file returned NULL.\n");
  return EXIT_SUCCESS;
}

/**
 * {@inheritdoc}
 */
int run_json_open_unit_tests(void) {
  if (check_json_open_of_a_valid_file() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_open_of_an_invalid_file() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_open_of_a_missing_file() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
