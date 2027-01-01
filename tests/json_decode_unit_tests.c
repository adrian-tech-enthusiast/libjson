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
 * @file json_decode_unit_tests.c
 * @brief The tests of json_decode().
 */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <allocator.h>
#include <str_copy.h>
#include <test.h>
#include <test_damaged_texts.h>
#include "json_decode_unit_tests.h"
#include "tree_checks.h"

/**
 * A text that has every kind of value, for the damaged copies.
 */
static const char mixed_document[] = "[{\"a\":\"x\\ny\",\"b\":\"\\u00e9\",\"c\":\"\xC3\xA9\",\"d\":1.25e3,\"e\":true,\"f\":null,\"g\":{},\"h\":false},[]]";

/**
 * Check that right texts keep all their parts, also both members with the same key.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_kept_documents(void) {
  const char *const documents[] = {
    "{}",
    "[]",
    "[[],{}]",
    "{\"a\":[]}",
    "{\"a\":{}}",
    "[{\"a\":1},{\"b\":2}]",
    "[{\"a\":1,\"b\":2},3]",
    "{\"x\":[{\"a\":1,\"b\":2},{\"c\":3}]}",
    "[{\"a\":\"x\"},{\"b\":\"y\",\"c\":\"z\"}]",
    "[{\"a\":[\"x\",\"y\"]},{\"b\":[\"z\"]}]",
    "{\"a\":true,\"b\":false,\"c\":null}",
    "[null,false]",
    "{\"a\":1,\"b\":2,\"a\":3}",
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(documents) / sizeof(documents[0]); i++) {
    failure_count += check_document(documents[i], documents[i], documents[i]);
  }
  return failure_count;
}

/**
 * Check the white space before and behind a value, and texts of nothing else.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_white_space(void) {
  size_t failure_count = check_document("a space before an array", " [1]", "[1]");
  failure_count += check_document("a tab before an array", "\t[1]", "[1]");
  failure_count += check_document("a line feed before an object", "\n{}", "{}");
  failure_count += check_document("a space before a number", " 1", "1");
  failure_count += check_document("a space behind an array", "[1] ", "[1]");
  failure_count += check_document("two spaces on both sides", "  {}  ", "{}");
  failure_count += check_document("a carriage return and a line feed behind a word", "null\r\n", "null");
  failure_count += check_document("no text at all", "", NULL);
  failure_count += check_document("three spaces and no value", "   ", NULL);
  return failure_count + check_document("each kind of white space and no value", " \t\n\r", NULL);
}

/**
 * Check the values of numbers, down to the smallest ones and to the sign of a zero.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_right_numbers(void) {
  const char *const documents[] = {"0", "-0", "10", "1.5", "1e5", "2E-3", "-0.5e+10", "-12.25", "5e-324", "1e-999"};
  const double numbers[] = {0.0, -0.0, 10.0, 1.5, 100000.0, 0.002, -5000000000.0, -12.25, 5e-324, 0.0};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(documents) / sizeof(documents[0]); i++) {
    struct json *node = json_decode(documents[i], NULL);
    double number = 99.0;
    enum json_status status = json_node_to_double(node, &number);
    bool is_same = unit_test_is_same_number(number, numbers[i]);
    failure_count += unit_test_report("json_decode() of a number", documents[i], status == JSON_OK && is_same);
    json_destroy(&node);
  }
  return failure_count;
}

/**
 * Check what looks like a number, and is none in JSON (RFC 8259, section 6) or in a double.
 * None of it may be read in part, such as "[1.2.3]" as 1.2.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_wrong_numbers(void) {
  const char *const documents[] = {"[-]", "[1.2.3]", "[1-2]", "[.5]", "[01]", "[+1]", "[1.]", "[-.5]", "[1e]", "[1e+]", "[-e5]", "[1.e5]", "[1ee5]", "[1e5e5]", "[1e999]", "[-1e999]"};
  return check_refused_documents("a wrong number", documents, sizeof(documents) / sizeof(documents[0]));
}

/**
 * Check texts that end too early, or have a wrong sign at one place.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_wrong_structure(void) {
  const char *const keys[] = {"{1:2}", "{a\":1}", "{\"a\" 1}", "{\"a\"=1}", "{\"a\",1}", "{\"a\":1,\"b\"}", "{\"a\":1,\"b\":{\"c\":2,\"d\"}}"};
  size_t failure_count = check_refused_documents("a wrong key", keys, sizeof(keys) / sizeof(keys[0]));
  const char *const values[] = {"t", "f", "[tru]", "{\"a\":fals}", "[,]", "[1,2,]", "[\"a\",]", "[{\"a\":1},]", "{\"a\":1,}", "{\"a\":1,\"b\":}"};
  failure_count += check_refused_documents("a wrong value", values, sizeof(values) / sizeof(values[0]));
  const char *const open_containers[] = {"{\"a\":1", "[1,2", "[1,", "[[1,2],"};
  return failure_count + check_refused_documents("an open array or object", open_containers, sizeof(open_containers) / sizeof(open_containers[0]));
}

/**
 * Check texts with more behind their value than white space (RFC 8259, section 2).
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_more_behind_value(void) {
  const char *const documents[] = {"2y08b", "\"ab\" junk", "\"ab\"\"cd\"", "{}x", "{\"a\":1}}", "[1],[2]", "[1] ]", "true false", "nullx"};
  return check_refused_documents("more behind the value", documents, sizeof(documents) / sizeof(documents[0]));
}

/**
 * Tell whether the place of a refusal is in the text, or right behind its end.
 *
 * @param const char *text
 *   The text.
 * @param const struct json_error *error
 *   The refusal.
 *
 * @return bool
 *   True when it is.
 */
static bool is_place_in_text(const char *text, const struct json_error *error) {
  const char *line = text;
  for (size_t i = 1; i < error->line && line != NULL; i++) {
    const char *line_end = strchr(line, '\n');
    line = (line_end != NULL) ? line_end + 1 : NULL;
  }
  if (line == NULL || error->line == 0) {
    return false;
  }

  size_t length = strcspn(line, "\n");
  return error->column >= 1 && error->column <= length + 1;
}

/**
 * Tell whether one more character behind the value makes the text a wrong one.
 *
 * @param const char *document
 *   A right text, whose value isn't a number.
 *
 * @return bool
 *   True when it is refused.
 */
static bool is_refused_with_more(const char *document) {
  char *longer_document = join_texts(document, "x", "");
  struct json *tree = json_decode(longer_document, NULL);
  bool is_refused = longer_document != NULL && tree == NULL;
  json_destroy(&tree);
  allocator_free(longer_document);
  return is_refused;
}

/**
 * Read a damaged copy. It is refused with a reason and a place, or it is a right text. The
 * library gets a copy in a block of exactly its size, so that Valgrind and the sanitizers see
 * a read behind its end.
 *
 * @param const char *bytes
 *   The copy, without a zero byte behind it. NULL when the length is 0.
 * @param size_t length
 *   The number of its bytes.
 * @param void *context
 *   Nothing.
 *
 * @return bool
 *   True when the library did one of the two.
 */
static bool read_damaged_copy(const char *bytes, size_t length, void *context) {
  (void)context; // unit_test_damaged_texts() asks for this argument.
  char *document = (length > 0) ? str_copy_characters(bytes, length) : str_copy_text("");
  struct json_error error = {.status = JSON_OK, .line = 99, .column = 99};
  struct json *tree = json_decode(document, &error);
  bool is_right = false;
  if (tree == NULL) {
    is_right = error.status == JSON_WRONG_FORM && error.reason[0] != '\0' && is_place_in_text(document, &error);
  } else {
    is_right = is_same_after_reading(tree) && is_refused_with_more(document);
  }
  json_destroy(&tree);
  allocator_free(document);
  return is_right;
}

/**
 * Check whole numbers at the end of what a double holds exactly, which is 2^53.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_long_whole_numbers(void) {
  size_t failure_count = check_document("2^53", "9007199254740992", "9007199254740992");
  failure_count += check_document("-2^53", "-9007199254740992", "-9007199254740992");
  failure_count += check_document("2^53 + 1, which becomes its neighbor", "9007199254740993", "9007199254740992");
  return failure_count + check_document("-2^53 - 1, which becomes its neighbor", "-9007199254740993", "-9007199254740992");
}

/** {@inheritdoc} */
size_t run_json_decode_unit_tests(void) {
  size_t failure_count = check_kept_documents();
  failure_count += check_long_whole_numbers();
  failure_count += check_white_space();
  failure_count += check_right_numbers();
  failure_count += check_wrong_numbers();
  failure_count += check_wrong_structure();
  failure_count += check_more_behind_value();
  size_t length = strlen(mixed_document);
  failure_count += unit_test_damaged_texts("the parser on every damaged copy of a document", mixed_document, length, read_damaged_copy, NULL);
  return failure_count;
}
