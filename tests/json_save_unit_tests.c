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
 * @file json_save_unit_tests.c
 * @brief The tests of json_save().
 */

/**
 * Ask the system's headers for POSIX, for symlink() and chmod().
 */
#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <math.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <file.h>
#include <test.h>
#include <test_files.h>
#include <test_surroundings.h>
#include "json_save_unit_tests.h"
#include "tree_checks.h"

/**
 * The file that a tree is saved to, one in a folder that isn't there, and one for a tree
 * that has no text.
 */
#define SAVED_FILE "json_save_unit_tests.json"
#define MISSING_FOLDER_FILE "json_save_unit_tests_missing/output.json"
#define REFUSED_FILE "json_save_unit_tests_refused.json"

/**
 * A device, which no file may replace.
 */
#define DEVICE "/dev/full"

/**
 * A symbolic link, the name that it leads to in the same folder, and the path of that file.
 */
#define LINK_FILE "json_save_unit_tests_link.json"
#define LINKED_NAME "json_save_unit_tests_linked.json"
#define LINKED_FILE LINKED_NAME

/**
 * What json_save() has asked of libfile last: whether to wait for the disk.
 */
static enum file_sync last_sync;

/**
 * Whether the disk of these tests refuses to sync the folder of a new file.
 */
static bool is_folder_refused;

/**
 * Write a file as libfile does it, under the name that the linker gives its function.
 *
 * @param const char *path
 *   The path of the file.
 * @param const char *text
 *   The text.
 * @param enum file_sync sync
 *   Whether to wait until the text is on the disk.
 * @param int *system_error_out
 *   Receives the system's number. It can be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the whole text is in the file. Otherwise why not.
 */
enum file_status __real_file_put_contents(const char *path, const char *text, enum file_sync sync, int *system_error_out);

/**
 * Take the place of file_put_contents(): it keeps whether to wait, and does the same. When the
 * folder is refused, it gives the answer of libfile for that, after the file is written.
 *
 * @param const char *path
 *   The path of the file.
 * @param const char *text
 *   The text.
 * @param enum file_sync sync
 *   Whether to wait until the text is on the disk.
 * @param int *system_error_out
 *   Receives the system's number. It can be NULL.
 *
 * @return enum file_status
 *   FILE_OK when the whole text is in the file. Otherwise why not.
 */
enum file_status __wrap_file_put_contents(const char *path, const char *text, enum file_sync sync, int *system_error_out);

/** {@inheritdoc} */
enum file_status __wrap_file_put_contents(const char *path, const char *text, enum file_sync sync, int *system_error_out) {
  last_sync = sync;
  enum file_status status = __real_file_put_contents(path, text, sync, system_error_out);
  if (status != FILE_OK || !is_folder_refused) {
    return status;
  }
  *system_error_out = EIO;
  return FILE_NAME_NOT_SYNCED;
}

/**
 * Check that the file holds the text of the tree, also in place of a longer one.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_saved_text(void) {
  const char *const documents[] = {"{\"name\":\"John\",\"age\":30}", "[1]"};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(documents) / sizeof(documents[0]); i++) {
    struct json *tree = json_decode(documents[i], NULL);
    enum json_status status = json_save(tree, SAVED_FILE, NULL);
    failure_count += unit_test_report("json_save()", documents[i], status == JSON_OK);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "the file with %s", documents[i]);
    failure_count += unit_test_file_text(name, SAVED_FILE, documents[i]);
    json_destroy(&tree);
  }
  (void)remove(SAVED_FILE); // A file that stays is noticed at the end of the program.
  return failure_count;
}

/**
 * Check that a file is on the disk when json_save() comes back, so that a power cut can't
 * take it.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_wait_for_disk(void) {
  struct json *tree = json_decode("[1]", NULL);
  last_sync = FILE_NOT_SYNCED;
  enum json_status status = json_save(tree, SAVED_FILE, NULL);
  json_destroy(&tree);
  (void)remove(SAVED_FILE); // A file that stays is noticed at the end of the program.
  return unit_test_report("json_save()", "it waits until the text is on the disk", status == JSON_OK && last_sync == FILE_SYNCED);
}

/**
 * Check a folder that can't be written to the disk: the new file is there, and the answer is
 * another one than for a file that isn't written.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_folder(void) {
  struct json *tree = json_decode("[1]", NULL);
  enum json_status first_status = json_save(tree, SAVED_FILE, NULL);
  json_destroy(&tree);
  tree = json_decode("[2]", NULL);
  struct json_error error = {.status = JSON_OK};
  is_folder_refused = true;
  enum json_status status = json_save(tree, SAVED_FILE, &error);
  is_folder_refused = false;
  json_destroy(&tree);
  size_t failure_count = unit_test_report("json_save()", "a folder that can't be synced has its own status", first_status == JSON_OK && status == JSON_NAME_NOT_SYNCED);
  failure_count += unit_test_report("json_save()", "the error has that status and the system's number", error.status == JSON_NAME_NOT_SYNCED && error.system_error == EIO);
  const char *system_words = strerror(EIO);
  const char *place = strstr(error.reason, system_words);
  failure_count += unit_test_report("json_save()", "its reason has the words of the system", place != NULL);
  failure_count += unit_test_file_text("the file whose folder can't be synced", SAVED_FILE, "[2]");
  (void)remove(SAVED_FILE); // A file that stays is noticed at the end of the program.
  return failure_count;
}

/**
 * A tree that can't be saved, and what json_save() says about it.
 */
struct refused_save {

  /**
   * The name of the case, for the report.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The tree.
   *
   * @var const struct json *tree.
   */
  const struct json *tree;

  /**
   * The path of the file.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * The status that is expected.
   *
   * @var enum json_status status.
   */
  enum json_status status;

  /**
   * The system's number that is expected; 0 when the system isn't asked.
   *
   * @var int system_error.
   */
  int system_error;

  /**
   * The reason that is expected.
   *
   * @var const char *reason.
   */
  const char *reason;
};

/**
 * Check what json_save() gives for a tree that it refuses, and what it writes down.
 *
 * @param const struct refused_save *expected
 *   The tree, the path, and what is expected.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refusal(const struct refused_save *expected) {
  struct json_error error = {.status = JSON_OK, .line = 7, .column = 7, .system_error = 7, .reason = "as before"};
  enum json_status status = json_save(expected->tree, expected->path, &error);
  bool is_right = (status == expected->status && error.status == status);
  size_t failure_count = unit_test_report(expected->name, "it is refused, and the error has the same status", is_right);
  is_right = (error.system_error == expected->system_error && error.line + error.column == 0);
  failure_count += unit_test_report(expected->name, "the error has the system's number, and no place", is_right);
  failure_count += unit_test_text(expected->name, error.reason, expected->reason);
  status = json_save(expected->tree, expected->path, NULL);
  return failure_count + unit_test_report(expected->name, "it is refused without a place for the reason too", status == expected->status);
}

/**
 * Check a folder that isn't there, a device, a call without a path or a tree, and trees that have
 * no text.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refusals(void) {
  struct json *tree = json_decode("[1]", NULL);
  struct json *deep_tree = build_nested_tree(JSON_ARRAY, JSON_MAX_DEPTH + 1);
  struct json *infinite_tree = json_object();
  struct json *port = json_number(INFINITY);
  json_object_add(infinite_tree, "port", port);
  const struct refused_save refusals[] = {
    {"json_save() into a missing folder", tree, MISSING_FOLDER_FILE, JSON_WRITE_FAILED, ENOENT, strerror(ENOENT)},
    {"json_save() into a device", tree, DEVICE, JSON_WRITE_FAILED, EINVAL, "The path leads to something else than a file"},
    {"json_save() without a path", tree, NULL, JSON_BAD_ARGUMENT, 0, "the path is NULL"},
    {"json_save() without a tree", NULL, REFUSED_FILE, JSON_BAD_ARGUMENT, 0, "there is no node"},
    {"json_save() of a tree that is too deep", deep_tree, REFUSED_FILE, JSON_TOO_LARGE, 0, "arrays and objects lie too deep inside each other"},
    {"json_save() of an infinite number", infinite_tree, REFUSED_FILE, JSON_NOT_FINITE, 0, "the member \"port\" has a number that isn't finite"},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(refusals) / sizeof(refusals[0]); i++) {
    failure_count += check_refusal(&refusals[i]);
  }
  json_destroy(&tree);
  json_destroy(&deep_tree);
  json_destroy(&infinite_tree);
  int remove_status = remove(REFUSED_FILE);
  return failure_count + unit_test_report("json_save()", "a tree without a text leaves no file", remove_status != 0);
}

/**
 * Check that nothing of an earlier refusal stays in the error when all goes well.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_cleared_error(void) {
  struct json_error error = {.status = JSON_NO_MEMORY, .line = 7, .column = 7, .system_error = 7, .reason = "as before"};
  struct json *tree = json_decode("[1]", NULL);
  enum json_status status = json_save(tree, SAVED_FILE, &error);
  json_destroy(&tree);
  (void)remove(SAVED_FILE); // A file that stays is noticed at the end of the program.
  bool is_empty = error.line + error.column == 0 && error.system_error == 0 && error.reason[0] == '\0';
  return unit_test_report("json_save()", "after a saved tree, the error says so, and nothing else", status == JSON_OK && error.status == JSON_OK && is_empty);
}

/**
 * A tree that is saved, and what came of it.
 */
struct saving {

  /**
   * The tree.
   *
   * @var const struct json *tree.
   */
  const struct json *tree;

  /**
   * What json_save() gave.
   *
   * @var enum json_status status.
   */
  enum json_status status;

  /**
   * What it wrote down.
   *
   * @var struct json_error error.
   */
  struct json_error error;
};

/**
 * Save a tree.
 *
 * @param void *context
 *   The tree, a struct saving *.
 */
static void save_tree(void *context) {
  struct saving *saving = context;
  saving->status = json_save(saving->tree, SAVED_FILE, &saving->error);
}

/**
 * Check that an earlier file stays as it was when the new text doesn't fit.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_full_disk(void) {
  struct json *tree = json_decode("[1]", NULL);
  enum json_status status = json_save(tree, SAVED_FILE, NULL);
  size_t failure_count = unit_test_report("json_save()", "an earlier file", status == JSON_OK);
  json_destroy(&tree);
  tree = json_decode("[1,2,3,4,5]", NULL);
  struct saving saving = {.tree = tree, .status = JSON_OK, .error = {.status = JSON_OK}};
  failure_count += unit_test_with_file_limit(4, save_tree, &saving);
  failure_count += unit_test_report("json_save()", "a text that doesn't fit is refused", saving.status == JSON_WRITE_FAILED);
  failure_count += unit_test_report("json_save()", "the error says that the file is too large", saving.error.system_error == EFBIG);
  json_destroy(&tree);
  failure_count += unit_test_file_text("the earlier file after that", SAVED_FILE, "[1]");
  (void)remove(SAVED_FILE); // A file that stays is noticed at the end of the program.
  bool is_gone = (unit_test_find_file(SAVED_FILE ".unfinished") == UNIT_TEST_NOT_FOUND);
  return failure_count + unit_test_report("json_save()", "it leaves no unfinished file", is_gone);
}

/**
 * Check a path that somebody else is saving to: that file is the one which gets the name.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_two_at_once(void) {
  struct file_draft *draft = NULL;
  if (file_draft_start(SAVED_FILE, &draft, NULL) != FILE_OK) {
    return unit_test_report("file_draft_start()", "there is a draft", false);
  }
  struct json *tree = json_decode("[1]", NULL);
  struct json_error error = {.status = JSON_OK};
  enum json_status status = json_save(tree, SAVED_FILE, &error);
  size_t failure_count = unit_test_report("json_save()", "a path that another one is saving to is refused", status == JSON_WRITE_FAILED && error.system_error == EWOULDBLOCK);
  enum file_status file_status = file_draft_finish(&draft, FILE_NOT_SYNCED, NULL);
  failure_count += unit_test_report("file_draft_finish()", "the other one isn't disturbed", file_status == FILE_OK);
  status = json_save(tree, SAVED_FILE, NULL);
  failure_count += unit_test_report("json_save()", "after that, the path is free", status == JSON_OK);
  json_destroy(&tree);
  (void)remove(SAVED_FILE); // A file that stays is noticed at the end of the program.
  return failure_count;
}

/**
 * Check that a symbolic link gives its place to the new file, and that the file behind it
 * stays as it was.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_symbolic_link(void) {
  struct json *tree = json_decode("[1]", NULL);
  enum json_status first_status = json_save(tree, LINKED_FILE, NULL);
  json_destroy(&tree);
  int link_result = symlink(LINKED_NAME, LINK_FILE);
  tree = json_decode("[2]", NULL);
  enum json_status status = json_save(tree, LINK_FILE, NULL);
  json_destroy(&tree);
  size_t failure_count = unit_test_report("json_save()", "a tree is saved over a symbolic link", first_status == JSON_OK && link_result == 0 && status == JSON_OK);
  failure_count += unit_test_file_text("the file in the place of the link", LINK_FILE, "[2]");
  failure_count += unit_test_file_text("the file that the link led to", LINKED_FILE, "[1]");
  (void)remove(LINK_FILE); // A file that stays is noticed at the end of the program.
  (void)remove(LINKED_FILE);
  return failure_count;
}

/**
 * Check that a file which only its owner may read stays such a file.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_permissions(void) {
  struct json *tree = json_decode("[1]", NULL);
  size_t failure_count = (json_save(tree, SAVED_FILE, NULL) != JSON_OK);
  failure_count += (chmod(SAVED_FILE, S_IRUSR | S_IWUSR) != 0);
  failure_count += (json_save(tree, SAVED_FILE, NULL) != JSON_OK);
  json_destroy(&tree);
  struct stat state = {.st_mode = 0};
  failure_count += (stat(SAVED_FILE, &state) != 0);
  (void)remove(SAVED_FILE); // A file that stays is noticed at the end of the program.
  mode_t permissions = state.st_mode & (S_IRWXU | S_IRWXG | S_IRWXO);
  return unit_test_report("json_save()", "the new file has the permissions of the earlier one", failure_count == 0 && permissions == (S_IRUSR | S_IWUSR));
}

/** {@inheritdoc} */
size_t run_json_save_unit_tests(void) {
  size_t failure_count = check_saved_text();
  failure_count += check_wait_for_disk();
  failure_count += check_refused_folder();
  failure_count += check_refusals();
  failure_count += check_cleared_error();
  failure_count += check_full_disk();
  failure_count += check_two_at_once();
  failure_count += check_symbolic_link();
  failure_count += check_permissions();
  return failure_count;
}
