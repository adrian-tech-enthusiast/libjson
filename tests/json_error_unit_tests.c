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
 * @file json_error_unit_tests.c
 * @brief The tests of the reasons, and of json_error_text().
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include <test_files.h>
#include "json_error_unit_tests.h"
#include "tree_checks.h"

/**
 * A file with a mistake, one that isn't there, and one in a folder that isn't there.
 */
#define ERROR_FILE "error.json"
#define MISSING_FILE "missing.json"
#define MISSING_FOLDER_FILE "missing/file.json"

/**
 * A device, which no file may replace.
 */
#define DEVICE "/dev/full"

/**
 * Room for the bytes of the longest file of these tests.
 */
#define FILE_SIZE 16

/**
 * A text with one mistake, and the same text without it.
 */
struct wrong_text {

  /**
   * The text with the mistake.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The text without it, so that nothing else is wrong.
   *
   * @var const char *right_text.
   */
  const char *right_text;

  /**
   * The place and the reason.
   *
   * @var const char *reason.
   */
  const char *reason;
};

/**
 * A file with zero bytes.
 */
struct wrong_file {

  /**
   * Its bytes.
   *
   * @var const char *bytes.
   */
  const char *bytes;

  /**
   * Their number.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * The place and the reason.
   *
   * @var const char *reason.
   */
  const char *reason;
};

/**
 * Name a wrong text for the report. A byte that isn't a visible character of ASCII stands
 * there as its number, such as <9> for a tab.
 *
 * @param const char *text
 *   The text, which is short: its name fits into NAME_SIZE.
 * @param size_t length
 *   The number of its bytes.
 * @param char name[NAME_SIZE]
 *   Receives the name.
 */
static void name_wrong_text(const char *text, size_t length, char name[NAME_SIZE]) {
  int name_length = snprintf(name, NAME_SIZE, "the text ");
  for (size_t i = 0; i < length; i++) {
    char *place = &name[name_length];
    size_t room = NAME_SIZE - (size_t)name_length;
    if (text[i] >= ' ' && text[i] <= '~') {
      name_length += snprintf(place, room, "%c", text[i]);
    } else {
      name_length += snprintf(place, room, "<%d>", (unsigned char)text[i]);
    }
  }
}

/**
 * Check a refusal: there is no tree, and the reason is right. The tree is freed.
 *
 * @param const char *name
 *   What was refused, for the report.
 * @param struct json *tree
 *   What the library gave.
 * @param const struct json_error *error
 *   The refusal.
 * @param const char *reason
 *   The right place and reason.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refusal(const char *name, struct json *tree, const struct json_error *error, const char *reason) {
  size_t failure_count = unit_test_report(name, "there is no tree", tree == NULL);
  json_destroy(tree);
  char text[JSON_ERROR_TEXT_SIZE] = "";
  int status = json_error_text(error, text, sizeof(text));
  failure_count += unit_test_report(name, "there is room for the reason", status == 0);
  return failure_count + unit_test_text(name, text, reason);
}

/**
 * Check texts that have one mistake each.
 *
 * @param const struct wrong_text *texts
 *   The texts.
 * @param size_t text_count
 *   Their number.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_wrong_texts(const struct wrong_text *texts, size_t text_count) {
  size_t failure_count = 0;
  for (size_t i = 0; i < text_count; i++) {
    char name[NAME_SIZE];
    size_t length = strlen(texts[i].text);
    name_wrong_text(texts[i].text, length, name);
    struct json_error error = {.line = 0, .column = 0, .reason = ""};
    struct json *tree = json_decode_with_error(texts[i].text, &error);
    failure_count += check_refusal(name, tree, &error, texts[i].reason);
    tree = json_decode(texts[i].right_text);
    failure_count += unit_test_report(name, "without the mistake, the text is right", tree != NULL);
    json_destroy(tree);
  }
  return failure_count;
}

/**
 * Check mistakes between the values, on the first line and on later ones.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_structure(void) {
  const struct wrong_text texts[] = {
    {"", "1", "line 1, column 1: a value is expected here"},
    {" \n\t ", " \n\t 1", "line 2, column 3: a value is expected here"},
    {"\xEF\xBB\xBF[1]", "[1]", "line 1, column 1: a byte order mark stands before the JSON text"},
    {"\xEF\xBB\xBF", "1", "line 1, column 1: a byte order mark stands before the JSON text"},
    {" \xEF\xBB\xBF[1]", " [1]", "line 1, column 2: a value is expected here"},
    {"\xEF\xBB[1]", "[1]", "line 1, column 1: a value is expected here"},
    {"[1,]", "[1,2]", "line 1, column 4: a value is expected here"},
    {"[1,", "[1]", "line 1, column 4: a value is expected here"},
    {"[1,\n tru]", "[1,\n true]", "line 2, column 2: a value is expected here"},
    {"{\"a\":}", "{\"a\":1}", "line 1, column 6: a value is expected here"},
    {"{\"a\":", "{\"a\":1}", "line 1, column 6: a value is expected here"},
    {"[1 2]", "[1,2]", "line 1, column 4: a comma or ] is expected here"},
    {"[1\r\n,2\r\n 3]", "[1\r\n,2\r\n]", "line 3, column 2: a comma or ] is expected here"},
    {"[[1,2]", "[[1,2]]", "line 1, column 7: a comma or ] is expected here"},
    {"{\"a\":1 \"b\":2}", "{\"a\":1,\"b\":2}", "line 1, column 8: a comma or } is expected here"},
    {"{\"a\":1", "{\"a\":1}", "line 1, column 7: a comma or } is expected here"},
    {"{\"a\":1,}", "{\"a\":1}", "line 1, column 8: a key in double quotes is expected here"},
    {"{a:1}", "{\"a\":1}", "line 1, column 2: a key in double quotes is expected here"},
    {"{\"a\" 1}", "{\"a\" :1}", "line 1, column 6: a colon is expected here"},
    {"{\"a\"=1}", "{\"a\":1}", "line 1, column 5: a colon is expected here"},
    {"[1] x", "[1] ", "line 1, column 5: nothing may follow the value"},
    {"{}\n{}", "{}\n", "line 2, column 1: nothing may follow the value"},
  };
  return check_wrong_texts(texts, sizeof(texts) / sizeof(texts[0]));
}

/**
 * Check mistakes in a number.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_numbers(void) {
  const struct wrong_text texts[] = {
    {"[1,2.5.1]", "[1,2.51]", "line 1, column 4: this is no JSON number"},
    {"[1e5e5]", "[1e55]", "line 1, column 2: this is no JSON number"},
    {"[1e5E5]", "[1e55]", "line 1, column 2: this is no JSON number"},
    {"[1+2]", "[12]", "line 1, column 2: this is no JSON number"},
    {"[01]", "[10]", "line 1, column 2: this is no JSON number"},
    {"[-]", "[-1]", "line 1, column 2: this is no JSON number"},
    {"[.5]", "[0.5]", "line 1, column 2: a value is expected here"},
    {"[1.]", "[1.0]", "line 1, column 2: this is no JSON number"},
    {"[1e+]", "[1e+1]", "line 1, column 2: this is no JSON number"},
    {"[1,1e309]", "[1,1e308]", "line 1, column 4: the number is too large for a double"},
    {"[-1e99999]", "[-1e-99999]", "line 1, column 2: the number is too large for a double"},
  };
  return check_wrong_texts(texts, sizeof(texts) / sizeof(texts[0]));
}

/**
 * Check mistakes in a string.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_strings(void) {
  const struct wrong_text texts[] = {
    {"[1,\"ab]", "[1,\"ab\"]", "line 1, column 4: this string never closes"},
    {"[\"ab\\\"]", "[\"ab\\\\\"]", "line 1, column 2: this string never closes"},
    {"[\"a\tb\"]", "[\"a\\tb\"]", "line 1, column 4: a control character in a string needs an escape"},
    {"[\"a\nb\"]", "[\"a\\nb\"]", "line 1, column 4: a control character in a string needs an escape"},
    {"[\"\\n\\x\"]", "[\"\\n\\\\x\"]", "line 1, column 5: JSON has no such escape"},
    {"{\"a\\q\":1}", "{\"a\\\\q\":1}", "line 1, column 4: JSON has no such escape"},
    {"[\"a\\u12g4\"]", "[\"a\\u1234\"]", "line 1, column 4: four hexadecimal digits must follow \\u"},
    {"[\"\\u0000\"]", "[\"\\u0001\"]", "line 1, column 3: a C text can't hold \\u0000"},
    {"[\"\\u12\"]", "[\"\\u1234\"]", "line 1, column 3: four hexadecimal digits must follow \\u"},
    {"[\"\\ud8g3\\ude00\"]", "[\"\\ud83d\\ude00\"]", "line 1, column 3: four hexadecimal digits must follow \\u"},
    {"[\"\\ud8\"]", "[\"\\ud83d\\ude00\"]", "line 1, column 3: four hexadecimal digits must follow \\u"},
    {"[\"\\ud83d\\u12g4\"]", "[\"\\ud83d\\ude00\"]", "line 1, column 9: four hexadecimal digits must follow \\u"},
    {"[\"\\ud83d\\ude\"]", "[\"\\ud83d\\ude00\"]", "line 1, column 9: four hexadecimal digits must follow \\u"},
    {"[\"\\ud83d\"]", "[\"\\ud83d\\ude00\"]", "line 1, column 3: the other half of a surrogate pair is missing"},
    {"[\"\\ud83dx\\ude00\"]", "[\"\\ud83d\\ude00\"]", "line 1, column 3: the other half of a surrogate pair is missing"},
    {"[\"\\ud83d\\u0041\"]", "[\"\\ud83d\\ude00\"]", "line 1, column 3: the other half of a surrogate pair is missing"},
    {"[\"\\ude00\"]", "[\"\\ud83d\\ude00\"]", "line 1, column 3: the other half of a surrogate pair is missing"},
  };
  return check_wrong_texts(texts, sizeof(texts) / sizeof(texts[0]));
}

/**
 * Check a text with one level too many.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_depth(void) {
  char text[JSON_MAX_DEPTH + 2];
  memset(text, '[', JSON_MAX_DEPTH + 1);
  text[JSON_MAX_DEPTH + 1] = '\0';
  struct json_error error = {.line = 0, .column = 0, .reason = ""};
  struct json *tree = json_decode_with_error(text, &error);
  return check_refusal("an array of 513 levels", tree, &error, "line 1, column 513: arrays and objects lie too deep inside each other");
}

/**
 * Check a right text, a missing text, a missing path, and a caller who doesn't want the reason.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_missing_reasons(void) {
  struct json_error error = {.line = 7, .column = 7, .reason = "as before"};
  struct json *tree = json_decode_with_error("[1]", &error);
  int is_same = error.line == 7 && error.column == 7 && strcmp(error.reason, "as before") == 0;
  size_t failure_count = unit_test_report("json_decode_with_error()", "a right text leaves the error alone", tree != NULL && is_same != 0);
  json_destroy(tree);
  tree = json_decode_with_error(NULL, &error);
  failure_count += check_refusal("json_decode_with_error() of NULL", tree, &error, "there is no text");
  tree = json_open_with_error(NULL, &error);
  failure_count += check_refusal("json_open_with_error() of NULL", tree, &error, "there is no path");
  tree = json_decode_with_error("[1", NULL);
  failure_count += unit_test_report("json_decode_with_error()", "a wrong text is refused without a place for the reason", tree == NULL);
  json_destroy(tree);
  return failure_count;
}

/**
 * Write a file, open it, and remove it again.
 *
 * @param const char *bytes
 *   What the file holds.
 * @param size_t length
 *   The number of bytes.
 * @param struct json_error *error
 *   Receives the reason of a refusal; may be NULL.
 *
 * @return struct json*
 *   What json_open_with_error() gives. NULL also when the file can't be written.
 */
static struct json* open_bytes(const char *bytes, size_t length, struct json_error *error) {
  if (unit_test_write_bytes(ERROR_FILE, bytes, length) != 0) {
    return NULL;
  }

  struct json *tree = json_open_with_error(ERROR_FILE, error);
  (void)remove(ERROR_FILE); // A file that stays is noticed at the end of the program.
  return tree;
}

/**
 * Check a file with a mistake, a right one, and one that isn't there.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_files(void) {
  const char wrong_text[] = "{\n  \"a\": 1,\n  \"b\" 2\n}\n";
  struct json_error error = {.line = 0, .column = 0, .reason = ""};
  struct json *tree = open_bytes(wrong_text, sizeof(wrong_text) - 1, &error);
  size_t failure_count = check_refusal("json_open_with_error() of a file with a mistake", tree, &error, "line 3, column 7: a colon is expected here");
  const char right_text[] = "{\n  \"a\": 1,\n  \"b\": 2\n}\n";
  tree = open_bytes(right_text, sizeof(right_text) - 1, &error);
  failure_count += check_tree_text("the file without the mistake", tree, "{\"a\":1,\"b\":2}");
  json_destroy(tree);
  tree = json_open_with_error(MISSING_FILE, &error);
  const char *system_reason = strerror(ENOENT);
  return failure_count + check_refusal("a missing file", tree, &error, system_reason);
}

/**
 * Check a file, and the same file with a space in the place of each zero byte.
 *
 * @param const struct wrong_file *file
 *   The file.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_zero_byte(const struct wrong_file *file) {
  char name[NAME_SIZE];
  name_wrong_text(file->bytes, file->length, name);
  struct json_error error = {.line = 0, .column = 0, .reason = ""};
  struct json *tree = open_bytes(file->bytes, file->length, &error);
  size_t failure_count = check_refusal(name, tree, &error, file->reason);
  char right_bytes[FILE_SIZE];
  for (size_t i = 0; i < file->length; i++) {
    right_bytes[i] = (file->bytes[i] == '\0') ? ' ' : file->bytes[i];
  }
  tree = open_bytes(right_bytes, file->length, &error);
  failure_count += unit_test_report(name, "with a space instead, the file is right", tree != NULL);
  json_destroy(tree);
  return failure_count;
}

/**
 * Check zero bytes at each kind of place in a file that is right without them.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_zero_bytes(void) {
  const struct wrong_file files[] = {
    {"[1]\0", 4, "line 1, column 4: JSON has no zero byte"},
    {"\0[1]", 4, "line 1, column 1: JSON has no zero byte"},
    {"[1]\0\0\n", 6, "line 1, column 4: JSON has no zero byte"},
    {"[\"a\0b\"]", 7, "line 1, column 4: JSON has no zero byte"},
    {"{\"a\0\":1}", 8, "line 1, column 4: JSON has no zero byte"},
    {"{\"a\"\0:1}", 8, "line 1, column 5: JSON has no zero byte"},
    {"{\"a\":\0001}", 8, "line 1, column 6: JSON has no zero byte"},
    {"[1\0,2]", 6, "line 1, column 3: JSON has no zero byte"},
    {"[1,\n2,\n \0 3]", 12, "line 3, column 2: JSON has no zero byte"},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
    failure_count += check_zero_byte(&files[i]);
  }
  struct json *tree = open_bytes("[1]\0", 4, NULL);
  failure_count += unit_test_report("json_open_with_error()", "a zero byte is refused without a place for the reason", tree == NULL);
  json_destroy(tree);
  return failure_count;
}

/**
 * Check files with a zero byte and another mistake: the first one is reported.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_mistakes_beside_zero_bytes(void) {
  const struct wrong_file files[] = {
    {"[1]\0garbage", 11, "line 1, column 4: JSON has no zero byte"},
    {"[1 2]\0", 6, "line 1, column 4: a comma or ] is expected here"},
    {"[1,]\0", 5, "line 1, column 4: a value is expected here"},
    {"[1 2]\n   \0", 10, "line 1, column 4: a comma or ] is expected here"},
    {"[tr\0ue]", 7, "line 1, column 4: JSON has no zero byte"},
    {"[fals\0e]", 8, "line 1, column 6: JSON has no zero byte"},
    {"[nu\0ll]", 7, "line 1, column 4: JSON has no zero byte"},
    {"[tru3\0]", 7, "line 1, column 2: a value is expected here"},
    {"[x\0]", 4, "line 1, column 2: a value is expected here"},
    {"[-\0001]", 5, "line 1, column 3: JSON has no zero byte"},
    {"[1.\0005]", 6, "line 1, column 4: JSON has no zero byte"},
    {"[1e\0005]", 6, "line 1, column 4: JSON has no zero byte"},
    {"[1e+\0005]", 7, "line 1, column 5: JSON has no zero byte"},
    {"[1.x\0]", 6, "line 1, column 2: this is no JSON number"},
    {"[01\0]", 5, "line 1, column 2: this is no JSON number"},
    {"[1.2.\0003]", 8, "line 1, column 2: this is no JSON number"},
    {"[1e999\0]", 8, "line 1, column 2: the number is too large for a double"},
    {"[\"a\tb\0\"]", 8, "line 1, column 4: a control character in a string needs an escape"},
    {"[1] x\0", 6, "line 1, column 5: nothing may follow the value"},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
    char name[NAME_SIZE];
    name_wrong_text(files[i].bytes, files[i].length, name);
    struct json_error error = {.line = 0, .column = 0, .reason = ""};
    struct json *tree = open_bytes(files[i].bytes, files[i].length, &error);
    failure_count += check_refusal(name, tree, &error, files[i].reason);
  }
  return failure_count;
}

/**
 * Check that the longest reason, at the farthest place, fits into JSON_ERROR_TEXT_SIZE.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_longest_error(void) {
  struct json_error error = {.line = SIZE_MAX, .column = SIZE_MAX, .reason = ""};
  memset(error.reason, 'x', sizeof(error.reason) - 1);
  char text[JSON_ERROR_TEXT_SIZE] = "";
  int status = json_error_text(&error, text, sizeof(text));
  size_t failure_count = unit_test_report("json_error_text()", "JSON_ERROR_TEXT_SIZE is enough for the longest error", status == 0);
  char expected[2 * JSON_ERROR_TEXT_SIZE];
  (void)snprintf(expected, sizeof(expected), "line %zu, column %zu: %s", error.line, error.column, error.reason);
  return failure_count + unit_test_text("the longest error", text, expected);
}

/**
 * Check a reason in a place that has room for its first bytes only.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_little_room(void) {
  const struct json_error error = {.line = 12, .column = 3, .reason = "why"};
  const char reason[] = "line 12, column 3: why";
  size_t failure_count = 0;
  for (size_t size = 1; size <= sizeof(reason); size++) {
    char text[sizeof(reason) + 1];
    memset(text, '*', sizeof(text));
    char expected[sizeof(reason)] = "";
    memcpy(expected, reason, size - 1);
    int status = json_error_text(&error, text, size);
    int expected_status = (size < sizeof(reason)) ? 1 : 0;
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "room for %zu bytes", size);
    failure_count += unit_test_report(name, "json_error_text() says whether the reason is cut", status == expected_status);
    failure_count += unit_test_text(name, text, expected);
    failure_count += unit_test_report(name, "the byte behind it is as before", text[size] == '*');
  }
  return failure_count;
}

/**
 * Check a place without any room: it is neither read nor written.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_no_room(void) {
  const struct json_error error = {.line = 12, .column = 3, .reason = "why"};

  // No zero byte ends the block, so Valgrind and the sanitizers see whoever reads it as a text.
  char *text = allocator_allocate(1, 1);
  if (text == NULL) {
    return unit_test_report("allocator_allocate()", "the place for the text", false);
  }

  // Half a letter: whoever cuts a text here takes it away.
  text[0] = '\xc3';
  int status = json_error_text(&error, text, 0);
  size_t failure_count = unit_test_report("json_error_text()", "no room is refused", status == 1);
  failure_count += unit_test_report("json_error_text()", "the place without room is as before", text[0] == '\xc3');
  allocator_free(text);
  return failure_count;
}

/**
 * Check a call without an error, and one without a place for the text.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_wrong_calls(void) {
  const struct json_error error = {.line = 12, .column = 3, .reason = "why"};

  // It ends with half a letter, which would be taken away if the library wrote here.
  char text[] = "as before\xc3";
  int status = json_error_text(NULL, text, sizeof(text));
  size_t failure_count = unit_test_report("json_error_text()", "a missing error is refused", status == 1);
  failure_count += unit_test_text("the place without an error", text, "as before\xc3");
  status = json_error_text(&error, NULL, sizeof(text));
  return failure_count + unit_test_report("json_error_text()", "a missing place for the text is refused", status == 1);
}

/**
 * Check that a reason isn't cut inside a letter of UTF-8.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_cut_letters(void) {
  // The letters have one, two, three and four bytes.
  const struct json_error error = {.line = 0, .column = 0, .reason = "a\xc3\xa9\xe2\x82\xac\xf0\x9f\x98\x80"};
  const char *const starts[] = {
    "",
    "a",
    "a",
    "a\xc3\xa9",
    "a\xc3\xa9",
    "a\xc3\xa9",
    "a\xc3\xa9\xe2\x82\xac",
    "a\xc3\xa9\xe2\x82\xac",
    "a\xc3\xa9\xe2\x82\xac",
    "a\xc3\xa9\xe2\x82\xac",
    "a\xc3\xa9\xe2\x82\xac\xf0\x9f\x98\x80",
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(starts) / sizeof(starts[0]); i++) {
    char text[JSON_ERROR_TEXT_SIZE];
    memset(text, '*', sizeof(text));
    int status = json_error_text(&error, text, i + 1);
    int expected_status = (strcmp(starts[i], error.reason) == 0) ? 0 : 1;
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "room for %zu bytes, and letters of more than one", i + 1);
    failure_count += unit_test_report(name, "json_error_text() says whether the reason is cut", status == expected_status);
    failure_count += unit_test_text(name, text, starts[i]);
  }
  return failure_count;
}

/**
 * Check the reasons that json_encode() and json_save() leave in errno.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_errno(void) {
  errno = 0;
  const char *text = json_encode(NULL);
  size_t failure_count = unit_test_report("json_encode()", "without a node", text == NULL && errno == EINVAL);
  errno = 0;
  int status = json_save(NULL, ERROR_FILE);
  failure_count += unit_test_report("json_save()", "without a node", status == 1 && errno == EINVAL);
  struct json *deep_tree = build_nested_tree(JSON_ARRAY, JSON_MAX_DEPTH + 1);
  errno = 0;
  text = json_encode(deep_tree);
  failure_count += unit_test_report("json_encode()", "a tree that is too deep", deep_tree != NULL && text == NULL && errno == EINVAL);
  errno = 0;
  status = json_save(deep_tree, ERROR_FILE);
  failure_count += unit_test_report("json_save()", "a tree that is too deep", status == 1 && errno == EINVAL);
  json_destroy(deep_tree);

  struct json *number = json_number(1.0);
  errno = 0;
  status = json_save(number, MISSING_FOLDER_FILE);
  failure_count += unit_test_report("json_save()", "into a folder that isn't there", status == 1 && errno == ENOENT);
  errno = 0;
  status = json_save(number, DEVICE);
  failure_count += unit_test_report("json_save()", "into a device", status == 1 && errno == EINVAL);
  errno = 0;
  status = json_save(number, NULL);
  failure_count += unit_test_report("json_save()", "without a path", status == 1 && errno == EINVAL);
  json_destroy(number);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_json_error_unit_tests(void) {
  size_t failure_count = check_structure();
  failure_count += check_numbers();
  failure_count += check_strings();
  failure_count += check_depth();
  failure_count += check_missing_reasons();
  failure_count += check_files();
  failure_count += check_zero_bytes();
  failure_count += check_mistakes_beside_zero_bytes();
  failure_count += check_longest_error();
  failure_count += check_little_room();
  failure_count += check_no_room();
  failure_count += check_wrong_calls();
  failure_count += check_cut_letters();
  failure_count += check_errno();
  return failure_count;
}
