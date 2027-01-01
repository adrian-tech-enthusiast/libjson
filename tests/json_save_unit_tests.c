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
#include <stdbool.h>
#include <stdio.h>
#include <sys/stat.h>
#include <unistd.h>
#include <allocator.h>
#include <filehelper.h>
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
 * Write a file as libfile does it, under the name that the linker gives its function.
 *
 * @param const char *path
 *   The path of the file.
 * @param const char *text
 *   The text.
 * @param enum file_sync sync
 *   Whether to wait until the text is on the disk.
 *
 * @return int
 *   0 when the whole text is in the file; otherwise 1, with the reason in errno.
 */
int __real_file_replace_contents(const char *path, const char *text, enum file_sync sync);

/**
 * Take the place of file_replace_contents(): it keeps the last argument, and does the same.
 *
 * @param const char *path
 *   The path of the file.
 * @param const char *text
 *   The text.
 * @param enum file_sync sync
 *   Whether to wait until the text is on the disk.
 *
 * @return int
 *   0 when the whole text is in the file; otherwise 1, with the reason in errno.
 */
int __wrap_file_replace_contents(const char *path, const char *text, enum file_sync sync);

/** {@inheritdoc} */
int __wrap_file_replace_contents(const char *path, const char *text, enum file_sync sync) {
  last_sync = sync;
  return __real_file_replace_contents(path, text, sync);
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
    struct json *tree = json_decode(documents[i]);
    int status = json_save(tree, SAVED_FILE);
    failure_count += unit_test_report("json_save()", documents[i], status == 0);
    char *saved = file_get_contents(SAVED_FILE);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "the file with %s", documents[i]);
    failure_count += unit_test_text(name, saved, documents[i]);
    allocator_free(saved);
    json_destroy(tree);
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
  struct json *tree = json_decode("[1]");
  last_sync = FILE_NOT_SYNCED;
  int status = json_save(tree, SAVED_FILE);
  json_destroy(tree);
  (void)remove(SAVED_FILE); // A file that stays is noticed at the end of the program.
  return unit_test_report("json_save()", "it waits until the text is on the disk", status == 0 && last_sync == FILE_SYNCED);
}

/**
 * Check a folder that isn't there, and a tree that has no text.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refusals(void) {
  struct json *tree = json_decode("[1]");
  int status = json_save(tree, MISSING_FOLDER_FILE);
  size_t failure_count = unit_test_report("json_save()", "a missing folder gives 1", status == 1);
  json_destroy(tree);

  tree = build_nested_tree(JSON_ARRAY, JSON_MAX_DEPTH + 1);
  status = json_save(tree, REFUSED_FILE);
  failure_count += unit_test_report("json_save()", "a tree that is too deep gives 1", tree != NULL && status == 1);
  json_destroy(tree);
  int remove_status = remove(REFUSED_FILE);
  failure_count += unit_test_report("json_save()", "a tree that is too deep leaves no file", remove_status != 0);
  return failure_count;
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
   * @var int status.
   */
  int status;

  /**
   * The reason in errno.
   *
   * @var int system_error.
   */
  int system_error;
};

/**
 * Save a tree.
 *
 * @param void *context
 *   The tree, a struct saving *.
 */
static void save_tree(void *context) {
  struct saving *saving = context;
  saving->status = json_save(saving->tree, SAVED_FILE);
  saving->system_error = errno;
}

/**
 * Check that an earlier file stays as it was when the new text doesn't fit.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_full_disk(void) {
  struct json *tree = json_decode("[1]");
  size_t failure_count = (json_save(tree, SAVED_FILE) == 0) ? 0 : 1;
  json_destroy(tree);
  tree = json_decode("[1,2,3,4,5]");
  struct saving saving = {.tree = tree, .status = 0, .system_error = 0};
  failure_count += unit_test_with_file_limit(4, save_tree, &saving);
  failure_count += unit_test_report("json_save()", "a text that doesn't fit gives 1, with the reason", saving.status == 1 && saving.system_error == EFBIG);
  json_destroy(tree);
  char *saved = file_get_contents(SAVED_FILE);
  failure_count += unit_test_text("the earlier file after that", saved, "[1]");
  allocator_free(saved);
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
  struct file_draft *draft = file_draft_start(SAVED_FILE);
  if (draft == NULL) {
    return unit_test_report("file_draft_start()", "there is a draft", false);
  }
  struct json *tree = json_decode("[1]");
  errno = 0;
  int status = json_save(tree, SAVED_FILE);
  size_t failure_count = unit_test_report("json_save()", "a path that another one is saving to gives 1", status == 1 && errno == EWOULDBLOCK);
  status = file_draft_finish(draft, FILE_NOT_SYNCED);
  failure_count += unit_test_report("file_draft_finish()", "the other one isn't disturbed", status == 0);
  status = json_save(tree, SAVED_FILE);
  failure_count += unit_test_report("json_save()", "after that, the path is free", status == 0);
  json_destroy(tree);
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
  struct json *tree = json_decode("[1]");
  size_t failure_count = json_save(tree, LINKED_FILE);
  json_destroy(tree);
  failure_count += (symlink(LINKED_NAME, LINK_FILE) != 0);
  tree = json_decode("[2]");
  failure_count += json_save(tree, LINK_FILE);
  json_destroy(tree);
  failure_count = unit_test_report("json_save()", "a tree is saved over a symbolic link", failure_count == 0);

  char *saved = file_get_contents(LINK_FILE);
  failure_count += unit_test_text("the file in the place of the link", saved, "[2]");
  allocator_free(saved);
  saved = file_get_contents(LINKED_FILE);
  failure_count += unit_test_text("the file that the link led to", saved, "[1]");
  allocator_free(saved);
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
  struct json *tree = json_decode("[1]");
  size_t failure_count = json_save(tree, SAVED_FILE);
  failure_count += (chmod(SAVED_FILE, S_IRUSR | S_IWUSR) != 0);
  failure_count += json_save(tree, SAVED_FILE);
  json_destroy(tree);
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
  failure_count += check_refusals();
  failure_count += check_full_disk();
  failure_count += check_two_at_once();
  failure_count += check_symbolic_link();
  failure_count += check_permissions();
  return failure_count;
}
