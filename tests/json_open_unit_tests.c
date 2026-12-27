/**
 * @file json_open_unit_tests.c
 * @brief The tests of json_open().
 */

/**
 * Ask the system's headers for POSIX, for pipe(), write() and close().
 */
#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <filehelper.h>
#include <test.h>
#include "json_open_unit_tests.h"
#include "tree_checks.h"

/**
 * The file that is read, and one that isn't there.
 */
#define DOCUMENT_FILE "json_open_unit_tests.json"
#define MISSING_FILE "json_open_unit_tests_missing.json"

/**
 * Check the tree of a file.
 *
 * @param const char *name
 *   What the file is, for the report.
 * @param const char *text
 *   What the file holds.
 * @param const char *expected
 *   The text of the tree; NULL when the file has to be refused.
 *
 * @return int
 *   The number of failures.
 */
static int check_file(const char *name, const char *text, const char *expected) {
  int status = file_put_contents(DOCUMENT_FILE, text);
  int failure_count = unit_test_report(name, status == 0, "it is written");
  struct json *tree = json_open(DOCUMENT_FILE);
  failure_count += check_tree_text(name, tree, expected);
  json_destroy(tree);
  (void)remove(DOCUMENT_FILE); // A file that stays is noticed at the end of the program.
  return failure_count;
}

/**
 * Check a pipe, which is read to its end.
 *
 * @return int
 *   The number of failures.
 */
static int check_pipe(void) {
  int ends[2];
  if (pipe(ends) != 0) {
    return unit_test_report("pipe()", 0, "there is a pipe");
  }

  const char text[] = "[1,2]";
  ssize_t written = write(ends[1], text, sizeof(text) - 1);
  (void)close(ends[1]); // What was written is in the pipe already.
  char path[NAME_SIZE];
  (void)snprintf(path, sizeof(path), "/dev/fd/%d", ends[0]);
  struct json *tree = json_open(path);
  (void)close(ends[0]); // It was only read.
  int failure_count = unit_test_report("write()", written == (ssize_t)(sizeof(text) - 1), "the text is in the pipe");
  failure_count += check_tree_text("a pipe", tree, text);
  json_destroy(tree);
  return failure_count;
}

/** {@inheritdoc} */
int run_json_open_unit_tests(void) {
  int failure_count = check_file("a file with an object", "{\"name\": \"John\", \"age\": 30}\n", "{\"name\":\"John\",\"age\":30}");
  failure_count += check_file("a file with a mistake", "{\"a\":1,\"b\"}", NULL);
  failure_count += check_file("an empty file", "", NULL);
  failure_count += check_pipe();
  const struct json *tree = json_open(MISSING_FILE);
  failure_count += unit_test_report("json_open()", tree == NULL, "a file that isn't there gives NULL");
  tree = json_open(NULL);
  failure_count += unit_test_report("json_open()", tree == NULL, "no path gives NULL");
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
