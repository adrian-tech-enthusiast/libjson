/*
  +----------------------------------------------------------------------+
  | Copyright 2024-2026 Adrián Morelos                                   |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file json_open_unit_tests.c
 * @brief The tests of json_open().
 */

/**
 * Ask the system's headers for POSIX, for pipe(), write() and close().
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <file.h>
#include <test.h>
#include <test_files.h>
#include "json_open_unit_tests.h"
#include "tree_checks.h"

/**
 * The file that is read, and one that isn't there.
 */
#define DOCUMENT_FILE "json_open_unit_tests.json"
#define MISSING_FILE "json_open_unit_tests_missing.json"

/**
 * A device whose bytes never end.
 */
#define ENDLESS_DEVICE "/dev/zero"

/**
 * A letter of two bytes, an e with an accent.
 */
#define LONG_LETTER "\xc3\xa9"

/**
 * What stands behind the next reasons, so that they become longer than any of the system;
 * NULL to leave them as they are.
 */
static const char *reason_ending = NULL;

/**
 * Write the reason of a failure as libfile does it, under the name that the linker gives its
 * function.
 *
 * @param enum file_status status
 *   What libfile gave.
 * @param int system_error
 *   The system's number.
 * @param const char *path
 *   The path, which stands behind the reason; NULL for the reason alone.
 * @param char *text_out
 *   Receives the text.
 * @param size_t size
 *   The number of bytes at text_out.
 */
void __real_file_error_text(enum file_status status, int system_error, const char *path, char *text_out, size_t size);

/**
 * Take the place of file_error_text(): it does the same, and puts reason_ending behind the
 * reason when there is one.
 *
 * @param enum file_status status
 *   What libfile gave.
 * @param int system_error
 *   The system's number.
 * @param const char *path
 *   The path, or NULL.
 * @param char *text_out
 *   Receives the text.
 * @param size_t size
 *   The number of bytes at text_out.
 */
void __wrap_file_error_text(enum file_status status, int system_error, const char *path, char *text_out, size_t size);

/** {@inheritdoc} */
void __wrap_file_error_text(enum file_status status, int system_error, const char *path, char *text_out, size_t size) {
  const char *ending = (reason_ending != NULL) ? reason_ending : path;
  __real_file_error_text(status, system_error, ending, text_out, size);
}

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
 * @return size_t
 *   The number of failures.
 */
static size_t check_file(const char *name, const char *text, const char *expected) {
  size_t failure_count = unit_test_write_text(DOCUMENT_FILE, text);
  struct json *tree = json_open(DOCUMENT_FILE, JSON_NO_LIMIT, NULL);
  failure_count += check_tree_text(name, tree, expected);
  json_destroy(&tree);
  (void)remove(DOCUMENT_FILE); // A file that stays is noticed at the end of the program.
  return failure_count;
}

/**
 * Check a pipe, which is read to its end.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_pipe(void) {
  int ends[2];
  if (pipe(ends) != 0) {
    return unit_test_report("pipe()", "there is a pipe", false);
  }

  const char text[] = "[1,2]";
  ssize_t written = write(ends[1], text, sizeof(text) - 1);
  (void)close(ends[1]); // What was written is in the pipe already.
  char path[NAME_SIZE];
  (void)snprintf(path, sizeof(path), "/dev/fd/%d", ends[0]);
  struct json *tree = json_open(path, JSON_NO_LIMIT, NULL);
  (void)close(ends[0]); // It was only read.
  size_t failure_count = unit_test_report("write()", "the text is in the pipe", written == (ssize_t)(sizeof(text) - 1));
  failure_count += check_tree_text("a pipe", tree, text);
  json_destroy(&tree);
  return failure_count;
}

/**
 * Write a text and as many letters of two bytes behind it as have room as a whole.
 *
 * @param char *text
 *   Receives them, with a closing zero byte.
 * @param size_t size
 *   The number of bytes at text.
 * @param const char *start
 *   The text, for which there is room.
 */
static void fill_with_letters(char *text, size_t size, const char *start) {
  int start_length = snprintf(text, size, "%s", start);
  size_t length = (size_t)start_length;
  while (length + sizeof(LONG_LETTER) <= size) {
    memcpy(&text[length], LONG_LETTER, sizeof(LONG_LETTER));
    length += sizeof(LONG_LETTER) - 1;
  }
}

/**
 * Check that a reason of the system which is too long for struct json_error loses its end, and
 * that no half of a letter stays there.
 *
 * @param const char *name
 *   What is special about it, for the report.
 * @param const char *first_letters
 *   What stands before the letters of two bytes.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_long_reason(const char *name, const char *first_letters) {
  char ending[2 * JSON_REASON_SIZE];
  fill_with_letters(ending, sizeof(ending), first_letters);
  struct json_error error = {.line = 7, .column = 7};
  reason_ending = ending;
  struct json *tree = json_open(MISSING_FILE, JSON_NO_LIMIT, &error);
  reason_ending = NULL;
  size_t failure_count = unit_test_report(name, "the file is refused, and the reason has no place", tree == NULL && error.line + error.column == 0);
  failure_count += unit_test_report(name, "the system's number stands beside the reason", error.status == JSON_READ_FAILED && error.system_error == ENOENT);
  json_destroy(&tree);

  char start[JSON_REASON_SIZE];
  const char *system_reason = strerror(ENOENT);
  (void)snprintf(start, sizeof(start), "%s: %s", system_reason, first_letters);
  char expected[JSON_REASON_SIZE];
  fill_with_letters(expected, sizeof(expected), start);
  return failure_count + unit_test_text(name, error.reason, expected);
}

/**
 * Check that a file is refused because it has more bytes than the limit, and that the reason has
 * the limit.
 *
 * @param const char *name
 *   What the file is, for the report.
 * @param const char *path
 *   The path.
 * @param size_t max_length
 *   The limit.
 * @param const char *reason
 *   The reason that is expected.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_too_large(const char *name, const char *path, size_t max_length, const char *reason) {
  struct json_error error = {.status = JSON_OK, .line = 7, .column = 7, .system_error = 7, .reason = "as before"};
  struct json *tree = json_open(path, max_length, &error);
  size_t failure_count = unit_test_report(name, "it is refused as too large", tree == NULL && error.status == JSON_TOO_LARGE);
  failure_count += unit_test_report(name, "the reason has no place, and no number of the system", error.line + error.column == 0 && error.system_error == 0);
  failure_count += unit_test_text(name, error.reason, reason);
  json_destroy(&tree);
  tree = json_open(path, max_length, NULL);
  failure_count += unit_test_report(name, "it is refused without a place for the reason too", tree == NULL);
  json_destroy(&tree);
  return failure_count;
}

/**
 * Check a file with as many bytes as the limit, with one more, a device that never ends, and a
 * limit of 0.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_limits(void) {
  const char text[] = "[1,2]";
  size_t failure_count = unit_test_write_text(DOCUMENT_FILE, text);
  struct json *tree = json_open(DOCUMENT_FILE, sizeof(text) - 1, NULL);
  failure_count += check_tree_text("a file with as many bytes as the limit", tree, text);
  json_destroy(&tree);
  failure_count += check_too_large("a file with one byte more than the limit", DOCUMENT_FILE, sizeof(text) - 2, "the file has more than 4 bytes");
  struct json_error error = {.status = JSON_OK};
  tree = json_open(DOCUMENT_FILE, 0, &error);
  failure_count += unit_test_report("json_open()", "a limit of 0 is refused", tree == NULL && error.status == JSON_BAD_ARGUMENT);
  failure_count += unit_test_text("a limit of 0", error.reason, "a limit of 0 bytes takes no file");
  json_destroy(&tree);
  (void)remove(DOCUMENT_FILE); // A file that stays is noticed at the end of the program.
  return failure_count + check_too_large("a device that never ends", ENDLESS_DEVICE, 1000, "the file has more than 1000 bytes");
}

/** {@inheritdoc} */
size_t run_json_open_unit_tests(void) {
  size_t failure_count = check_file("a file with an object", "{\"name\": \"John\", \"age\": 30}\n", "{\"name\":\"John\",\"age\":30}");
  failure_count += check_file("a file with a mistake", "{\"a\":1,\"b\"}", NULL);
  failure_count += check_file("an empty file", "", NULL);
  failure_count += check_pipe();
  failure_count += check_limits();

  // One more letter of one byte moves all others, so the room ends inside of a letter in one
  // of the two.
  failure_count += check_long_reason("a long reason", "a");
  failure_count += check_long_reason("a long reason with one more byte", "ab");
  const struct json *tree = json_open(MISSING_FILE, JSON_NO_LIMIT, NULL);
  failure_count += unit_test_report("json_open()", "a file that isn't there gives NULL", tree == NULL);
  tree = json_open(NULL, JSON_NO_LIMIT, NULL);
  failure_count += unit_test_report("json_open()", "no path gives NULL", tree == NULL);
  return failure_count;
}
