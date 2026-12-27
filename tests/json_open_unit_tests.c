/**
 * @file json_open_unit_tests.c
 * @brief The tests of json_open().
 */

#include <stdio.h>
#include <stdlib.h>
#include <filehelper.h>
#include <test.h>
#include "json_open_unit_tests.h"
#include "tree_checks.h"

/**
 * The file that is read, and one that isn't there.
 */
#define DOCUMENT_FILE "build/json_open_unit_tests.json"
#define MISSING_FILE "build/json_open_unit_tests_missing.json"

/**
 * Check the tree of a file.
 *
 * @param const char *text
 *   What the file holds.
 * @param const char *expected
 *   The text of the tree; NULL when the file has to be refused.
 *
 * @return int
 *   The number of failures.
 */
static int check_file(const char *text, const char *expected) {
  int status = file_put_contents(DOCUMENT_FILE, text);
  int failure_count = unit_test_report("file_put_contents()", status == 0, "the file is written");
  struct json *tree = json_open(DOCUMENT_FILE);
  failure_count += check_tree_text("json_open()", tree, expected);
  json_destroy(tree);
  (void)remove(DOCUMENT_FILE); // Only the next run would see it, and writes it anew.
  return failure_count;
}

/** {@inheritdoc} */
int run_json_open_unit_tests(void) {
  int failure_count = check_file("{\"name\": \"John\", \"age\": 30}\n", "{\"name\":\"John\",\"age\":30}");
  failure_count += check_file("{\"a\":1,\"b\"}", NULL);
  failure_count += check_file("", NULL);
  const struct json *tree = json_open(MISSING_FILE);
  failure_count += unit_test_report("json_open()", tree == NULL, "a file that isn't there gives NULL");
  tree = json_open(NULL);
  failure_count += unit_test_report("json_open()", tree == NULL, "no path gives NULL");
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
