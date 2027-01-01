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
 * @brief The tests of the reasons, of json_error_text() and of json_refuse().
 */

#include <errno.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include <test_files.h>
#include "json_error_unit_tests.h"
#include "tree_checks.h"

/**
 * A file with a mistake, and one that isn't there.
 */
#define ERROR_FILE "error.json"
#define MISSING_FILE "missing.json"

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
 * A reason of another library, and what stands in the error.
 */
struct own_reason {

  /**
   * What it is, for the report.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * How many letters stand in front of the text.
   *
   * @var size_t letter_count.
   */
  size_t letter_count;

  /**
   * The text behind them.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * What the error has behind the letters.
   *
   * @var const char *shown_text.
   */
  const char *shown_text;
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
 * Check a refusal: there is no tree, and the status and the reason are right. The tree is freed.
 *
 * @param const char *name
 *   What was refused, for the report.
 * @param struct json *tree
 *   What the library gave.
 * @param const struct json_error *error
 *   The refusal.
 * @param enum json_status status
 *   The right status.
 * @param const char *reason
 *   The right place and reason.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refusal(const char *name, struct json *tree, const struct json_error *error, enum json_status status, const char *reason) {
  size_t failure_count = unit_test_report(name, "there is no tree", tree == NULL);
  json_destroy(&tree);
  bool has_number = (error->system_error != 0);
  failure_count += unit_test_report(name, "it has its status, and a number only from the system", error->status == status && has_number == (status == JSON_READ_FAILED));
  char text[JSON_ERROR_TEXT_SIZE] = "";
  json_error_text(error, text);
  return failure_count + unit_test_text(name, text, reason);
}

/**
 * Check texts that have one mistake each.
 *
 * @param enum json_status status
 *   The status that each of them gets.
 * @param const struct wrong_text *texts
 *   The texts.
 * @param size_t text_count
 *   Their number.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_wrong_texts(enum json_status status, const struct wrong_text *texts, size_t text_count) {
  size_t failure_count = 0;
  for (size_t i = 0; i < text_count; i++) {
    char name[NAME_SIZE];
    size_t length = strlen(texts[i].text);
    name_wrong_text(texts[i].text, length, name);
    struct json_error error = {.status = JSON_OK};
    struct json *tree = json_decode(texts[i].text, &error);
    failure_count += check_refusal(name, tree, &error, status, texts[i].reason);
    tree = json_decode(texts[i].right_text, NULL);
    failure_count += unit_test_report(name, "without the mistake, the text is right", tree != NULL);
    json_destroy(&tree);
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
    {"{\"a\":1,}", "{\"a\":1}", "line 1, column 8: a name in double quotes is expected here"},
    {"{a:1}", "{\"a\":1}", "line 1, column 2: a name in double quotes is expected here"},
    {"{\"a\" 1}", "{\"a\" :1}", "line 1, column 6: a colon is expected here"},
    {"{\"a\"=1}", "{\"a\":1}", "line 1, column 5: a colon is expected here"},
    {"[1] x", "[1] ", "line 1, column 5: nothing may follow the value"},
    {"{}\n{}", "{}\n", "line 2, column 1: nothing may follow the value"},
  };
  return check_wrong_texts(JSON_WRONG_FORM, texts, sizeof(texts) / sizeof(texts[0]));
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
  };
  size_t failure_count = check_wrong_texts(JSON_WRONG_FORM, texts, sizeof(texts) / sizeof(texts[0]));
  const struct wrong_text large_texts[] = {
    {"[1,1e309]", "[1,1e308]", "line 1, column 4: the number is too large for a double"},
    {"[-1e99999]", "[-1e-99999]", "line 1, column 2: the number is too large for a double"},
  };
  return failure_count + check_wrong_texts(JSON_TOO_LARGE, large_texts, sizeof(large_texts) / sizeof(large_texts[0]));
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
  return check_wrong_texts(JSON_WRONG_FORM, texts, sizeof(texts) / sizeof(texts[0]));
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
  struct json_error error = {.status = JSON_OK};
  struct json *tree = json_decode(text, &error);
  return check_refusal("an array of 513 levels", tree, &error, JSON_TOO_LARGE, "line 1, column 513: arrays and objects lie too deep inside each other");
}

/**
 * Check a right text, a missing text, a missing path, and a caller who doesn't want the
 * reason.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_missing_reasons(void) {
  struct json_error error = {.status = JSON_NO_MEMORY, .line = 7, .column = 7, .system_error = 7, .reason = "as before"};
  struct json *tree = json_decode("[1]", &error);
  bool is_empty = error.line + error.column == 0 && error.system_error == 0 && error.reason[0] == '\0';
  size_t failure_count = unit_test_report("json_decode()", "after a right text, the error says so, and nothing else", tree != NULL && error.status == JSON_OK && is_empty);
  json_destroy(&tree);
  tree = json_decode(NULL, &error);
  failure_count += check_refusal("json_decode() of NULL", tree, &error, JSON_BAD_ARGUMENT, "there is no text");
  tree = json_open(NULL, JSON_NO_LIMIT, &error);
  failure_count += check_refusal("json_open() of NULL", tree, &error, JSON_BAD_ARGUMENT, "there is no path");
  tree = json_decode("[1", NULL);
  failure_count += unit_test_report("json_decode()", "a wrong text is refused without a place for the reason", tree == NULL);
  json_destroy(&tree);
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
 *   What json_open() gives. NULL also when the file can't be written.
 */
static struct json* open_bytes(const char *bytes, size_t length, struct json_error *error) {
  if (unit_test_write_bytes(ERROR_FILE, bytes, length) != 0) {
    return NULL;
  }

  struct json *tree = json_open(ERROR_FILE, JSON_NO_LIMIT, error);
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
  struct json_error error = {.status = JSON_OK};
  struct json *tree = open_bytes(wrong_text, sizeof(wrong_text) - 1, &error);
  size_t failure_count = check_refusal("json_open() of a file with a mistake", tree, &error, JSON_WRONG_FORM, "line 3, column 7: a colon is expected here");
  const char right_text[] = "{\n  \"a\": 1,\n  \"b\": 2\n}\n";
  tree = open_bytes(right_text, sizeof(right_text) - 1, &error);
  failure_count += check_tree_text("the file without the mistake", tree, "{\"a\":1,\"b\":2}");
  json_destroy(&tree);
  tree = json_open(MISSING_FILE, JSON_NO_LIMIT, &error);
  const char *system_reason = strerror(ENOENT);
  return failure_count + check_refusal("a missing file", tree, &error, JSON_READ_FAILED, system_reason);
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
  struct json_error error = {.status = JSON_OK};
  struct json *tree = open_bytes(file->bytes, file->length, &error);
  size_t failure_count = check_refusal(name, tree, &error, JSON_WRONG_FORM, file->reason);
  char right_bytes[FILE_SIZE];
  for (size_t i = 0; i < file->length; i++) {
    right_bytes[i] = (file->bytes[i] == '\0') ? ' ' : file->bytes[i];
  }
  tree = open_bytes(right_bytes, file->length, &error);
  failure_count += unit_test_report(name, "with a space instead, the file is right", tree != NULL);
  json_destroy(&tree);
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
  failure_count += unit_test_report("json_open()", "a zero byte is refused without a place for the reason", tree == NULL);
  json_destroy(&tree);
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
    {"[\"a\tb\0\"]", 8, "line 1, column 4: a control character in a string needs an escape"},
    {"[1] x\0", 6, "line 1, column 5: nothing may follow the value"},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
    char name[NAME_SIZE];
    name_wrong_text(files[i].bytes, files[i].length, name);
    struct json_error error = {.status = JSON_OK};
    struct json *tree = open_bytes(files[i].bytes, files[i].length, &error);
    failure_count += check_refusal(name, tree, &error, JSON_WRONG_FORM, files[i].reason);
  }
  struct json_error error = {.status = JSON_OK};
  struct json *tree = open_bytes("[1e999\0]", 8, &error);
  return failure_count + check_refusal("the text [1e999<0>]", tree, &error, JSON_TOO_LARGE, "line 1, column 2: the number is too large for a double");
}

/**
 * Check that the longest reason, at the farthest place, fits into JSON_ERROR_TEXT_SIZE.
 *
 * @return size_t
 *   0 when the whole text is there; otherwise 1.
 */
static size_t check_longest_error(void) {
  struct json_error error = {.status = JSON_WRONG_FORM, .line = SIZE_MAX, .column = SIZE_MAX};
  memset(error.reason, 'x', sizeof(error.reason) - 1);
  char text[JSON_ERROR_TEXT_SIZE] = "";
  json_error_text(&error, text);
  char expected[2 * JSON_ERROR_TEXT_SIZE];
  (void)snprintf(expected, sizeof(expected), "line %zu, column %zu: %s", error.line, error.column, error.reason);
  return unit_test_text("the longest error", text, expected);
}

/**
 * Check an error that refuses nothing, and a call without one.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_empty_errors(void) {
  char text[JSON_ERROR_TEXT_SIZE] = "as before";
  json_error_text(NULL, text);
  size_t failure_count = unit_test_text("json_error_text() of NULL", text, "");
  struct json_error error = {.status = JSON_NO_MEMORY, .reason = "as before"};
  struct json *tree = json_decode("[1]", &error);
  json_destroy(&tree);
  (void)snprintf(text, sizeof(text), "as before"); // It fits.
  json_error_text(&error, text);
  return failure_count + unit_test_text("json_error_text() after a right text", text, "");
}

/**
 * Check what json_refuse() makes of a reason: one that is too long is cut between two characters,
 * and a control character becomes a space.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_own_reasons(void) {
  static const struct own_reason reasons[] = {
    {"a short reason", 0, "the rows differ in length", "the rows differ in length"},
    {"a reason that just fits", JSON_REASON_SIZE - 3, "yz", "yz"},
    {"a reason with one letter too many", JSON_REASON_SIZE - 3, "yzz", "yz"},
    {"a reason whose last letter has two bytes and fits", JSON_REASON_SIZE - 3, "\xC3\xA9", "\xC3\xA9"},
    {"a reason whose last letter would be cut in two", JSON_REASON_SIZE - 2, "\xC3\xA9", ""},
    {"a reason with a line break, a tab and a delete", 2, "\na\tb\x7F", " a b "},
    {"a reason with a control character of two bytes", 2, "\xC2\x85z", " z"},
    {"a reason that is the empty text", 0, "", ""},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(reasons) / sizeof(reasons[0]); i++) {
    char letters[JSON_REASON_SIZE] = "";
    memset(letters, 'x', reasons[i].letter_count);
    char reason[2 * JSON_REASON_SIZE];
    char expected[2 * JSON_REASON_SIZE];
    (void)snprintf(reason, sizeof(reason), "%s%s", letters, reasons[i].text); // It fits.
    (void)snprintf(expected, sizeof(expected), "%s%s", letters, reasons[i].shown_text); // It fits.
    struct json_error error = {.reason = "as before"};
    json_refuse(&error, JSON_WRONG_FORM, reason);
    failure_count += unit_test_text(reasons[i].name, error.reason, expected);
  }
  return failure_count;
}

/**
 * Check what json_refuse() leaves of an earlier error, and its calls without an error and without a
 * reason.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_again(void) {
  struct json_error error = {.status = JSON_READ_FAILED, .line = 3, .column = 14, .system_error = EIO, .reason = "a comma is expected here"};
  json_refuse(&error, JSON_TOO_SMALL, "the table has no row");
  size_t failure_count = unit_test_report("a second refusal", "it has the new status", error.status == JSON_TOO_SMALL);
  failure_count += unit_test_report("a second refusal", "it has no place, and no number of the system", error.line == 0 && error.column == 0 && error.system_error == 0);
  char text[JSON_ERROR_TEXT_SIZE] = "as before";
  json_error_text(&error, text);
  failure_count += unit_test_text("the sentence of a second refusal", text, "the table has no row");

  json_refuse(&error, JSON_WRONG_FORM, &error.reason[4]);
  failure_count += unit_test_text("a reason that stands in the error itself", error.reason, "table has no row");
  json_refuse(NULL, JSON_WRONG_FORM, "nobody wants it");
  json_refuse(&error, JSON_NO_MEMORY, NULL);
  bool is_empty = (error.status == JSON_NO_MEMORY && error.reason[0] == '\0');
  return failure_count + unit_test_report("a refusal without a reason", "it has its status and the empty text", is_empty);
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
  failure_count += check_empty_errors();
  failure_count += check_own_reasons();
  failure_count += check_refused_again();
  return failure_count;
}
