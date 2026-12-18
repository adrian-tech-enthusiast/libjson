#include <stdio.h>
#include <stdlib.h>
#include <filehelper.h>
#include "../include/json.h"
#include "../src/open.h"
#include "json_open_unit_tests.h"

// The file the check writes the invalid JSON into; build/ is the
// repository's output directory, and the test app runs from the
// repository root.
static const char *invalid_file_path = "build/json_open_unit_tests.json";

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
 * {@inheritdoc}
 */
int run_json_open_unit_tests(void) {
  if (check_json_open_of_an_invalid_file() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
