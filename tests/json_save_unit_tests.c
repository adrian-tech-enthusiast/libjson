/**
 * @file json_save_unit_tests.c
 * @brief The tests of json_save().
 */

#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <filehelper.h>
#include <test.h>
#include "json_save_unit_tests.h"
#include "tree_checks.h"

/**
 * The file that a tree is saved to, one in a folder that isn't there, and one for a tree
 * that has no text.
 */
#define SAVED_FILE "build/json_save_unit_tests.json"
#define MISSING_FOLDER_FILE "build/json_save_unit_tests_missing/output.json"
#define REFUSED_FILE "build/json_save_unit_tests_refused.json"

/**
 * Check that the file holds the text of the tree, also in place of a longer one.
 *
 * @return int
 *   The number of failures.
 */
static int check_saved_text(void) {
  const char *const documents[] = {"{\"name\":\"John\",\"age\":30}", "[1]"};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(documents) / sizeof(documents[0]); i++) {
    struct json *tree = json_decode(documents[i]);
    int status = json_save(tree, SAVED_FILE);
    failure_count += unit_test_report("json_save()", status == 0, "a tree is saved");
    char *saved = file_get_contents(SAVED_FILE);
    failure_count += unit_test_text("the text in the file", saved, documents[i]);
    allocator_free(saved);
    json_destroy(tree);
  }
  (void)remove(SAVED_FILE); // Only the next run would see it, and writes it anew.
  return failure_count;
}

/**
 * Check a folder that isn't there, and a tree that has no text.
 *
 * @return int
 *   The number of failures.
 */
static int check_refusals(void) {
  struct json *tree = json_decode("[1]");
  int status = json_save(tree, MISSING_FOLDER_FILE);
  int failure_count = unit_test_report("json_save()", status == 1, "a missing folder gives 1");
  json_destroy(tree);

  tree = build_nested_arrays(JSON_MAX_DEPTH + 1);
  status = json_save(tree, REFUSED_FILE);
  failure_count += unit_test_report("json_save()", tree != NULL && status == 1, "a tree that is too deep gives 1");
  json_destroy(tree);
  int remove_status = remove(REFUSED_FILE);
  failure_count += unit_test_report("json_save()", remove_status != 0, "a tree that is too deep leaves no file");
  return failure_count;
}

/** {@inheritdoc} */
int run_json_save_unit_tests(void) {
  int failure_count = check_saved_text();
  failure_count += check_refusals();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
