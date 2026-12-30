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
 * @file json_limits_unit_tests.c
 * @brief The tests of what may stand between the parts of a text, and of deep trees.
 */

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <strutils.h>
#include <test.h>
#include "json_limits_unit_tests.h"
#include "tree_checks.h"

/**
 * Room for a text whose parts are joined.
 */
#define JOINED_SIZE 128

/**
 * A text that is far deeper than any stack, and a tree.
 */
#define VERY_DEEP_TEXT_LEVELS 10000000
#define VERY_DEEP_TREE_LEVELS 1000000

/**
 * A text in its parts: two of them can have white space between them.
 */
struct divided_text {

  /**
   * The parts.
   *
   * @var const char *const *parts.
   */
  const char *const *parts;

  /**
   * The number of parts.
   *
   * @var size_t part_count.
   */
  size_t part_count;

  /**
   * What json_encode() writes of the text.
   *
   * @var const char *compact_text.
   */
  const char *compact_text;

  /**
   * 1 when a part is a number, which a visible character can make another number; otherwise 0.
   *
   * @var int has_numbers.
   */
  int has_numbers;
};

/**
 * Join the parts of a text, with one byte before one of them.
 *
 * @param const struct divided_text *divided
 *   The text.
 * @param size_t place
 *   The part that gets the byte before it; the number of parts for the end.
 * @param int byte
 *   The byte.
 * @param char *text
 *   Receives the text, with room for JOINED_SIZE bytes.
 */
static void join_with_byte(const struct divided_text *divided, size_t place, int byte, char *text) {
  size_t length = 0;
  for (size_t i = 0; i <= divided->part_count; i++) {
    if (i == place) {
      text[length] = (char)(unsigned char)byte;
      length++;
    }
    if (i < divided->part_count) {
      size_t part_length = strlen(divided->parts[i]);
      memcpy(&text[length], divided->parts[i], part_length);
      length += part_length;
    }
  }
  text[length] = '\0';
}

/**
 * Tell whether one byte between two parts does what it has to do: a space, a tab, an LF and a
 * CR change nothing, and each other byte is refused (RFC 8259, section 2).
 *
 * @param const struct divided_text *divided
 *   The text.
 * @param size_t place
 *   The part that gets the byte before it; the number of parts for the end.
 * @param int byte
 *   The byte.
 *
 * @return int
 *   1 when it does; otherwise 0.
 */
static int is_treated_right(const struct divided_text *divided, size_t place, int byte) {
  char text[JOINED_SIZE];
  join_with_byte(divided, place, byte, text);
  struct json *tree = json_decode(text);
  if (strchr(" \t\n\r", byte) == NULL) {
    json_destroy(tree);
    return tree == NULL;
  }

  char *encoded = json_encode(tree);
  json_destroy(tree);
  int is_same = encoded != NULL && strcmp(encoded, divided->compact_text) == 0;
  allocator_free(encoded);
  return is_same;
}

/**
 * Check every byte at every place of a text.
 *
 * @param const struct divided_text *divided
 *   The text.
 *
 * @return int
 *   0 when each one is treated right; otherwise 1.
 */
static int check_every_byte(const struct divided_text *divided) {
  int wrong_count = 0;
  for (size_t place = 0; place <= divided->part_count; place++) {
    for (int byte = 1; byte <= UCHAR_MAX; byte++) {
      int is_visible = byte > ' ' && byte <= '~';
      if (is_visible != 0 && divided->has_numbers != 0) {
        continue;
      }
      if (!is_treated_right(divided, place, byte)) {
        printf("  The byte %d before part %zu is treated wrong.\n", byte, place);
        wrong_count++;
      }
    }
  }
  return unit_test_report("each byte between the parts of a text", wrong_count == 0, divided->compact_text);
}

/**
 * Check a text without numbers, and one with them.
 *
 * @return int
 *   The number of failures.
 */
static int check_bytes_between_parts(void) {
  const char *const word_parts[] = {"[", "true", ",", "{", "\"a\"", ":", "null", "}", ",", "\"b\"", "]"};
  const struct divided_text words = {word_parts, sizeof(word_parts) / sizeof(word_parts[0]), "[true,{\"a\":null},\"b\"]", 0};
  const char *const number_parts[] = {"{", "\"a\"", ":", "-1.5", ",", "\"b\"", ":", "[", "2", ",", "3", "]", "}"};
  const struct divided_text numbers = {number_parts, sizeof(number_parts) / sizeof(number_parts[0]), "{\"a\":-1.5,\"b\":[2,3]}", 1};
  return check_every_byte(&words) + check_every_byte(&numbers);
}

/**
 * Write a text whose arrays or objects lie inside each other.
 *
 * @param const char *opening
 *   What opens one level, such as "[".
 * @param size_t level_count
 *   The number of levels.
 * @param const char *middle
 *   What stands inside the last one.
 * @param const char *closing
 *   What closes one level. It can be empty.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(). NULL when the memory is missing.
 */
static char* write_nested_text(const char *opening, size_t level_count, const char *middle, const char *closing) {
  struct st_buffer *buffer = st_buffer_create(0);

  // The buffer remembers when it refuses a piece, and then it gives no text.
  for (size_t i = 0; i < level_count; i++) {
    (void)st_buffer_append(buffer, opening);
  }
  (void)st_buffer_append(buffer, middle);
  for (size_t i = 0; i < level_count; i++) {
    (void)st_buffer_append(buffer, closing);
  }
  char *text = st_buffer_take_text(buffer);
  st_buffer_destroy(buffer);
  return text;
}

/**
 * Check texts at the limit, and with one level more.
 *
 * @param const char *opening
 *   What opens one level.
 * @param size_t level_count
 *   The number of levels that fit.
 * @param const char *middle
 *   What stands inside the last one.
 * @param const char *closing
 *   What closes one level.
 *
 * @return int
 *   The number of failures.
 */
static int check_depth(const char *opening, size_t level_count, const char *middle, const char *closing) {
  char name[NAME_SIZE];
  char *text = write_nested_text(opening, level_count, middle, closing);
  struct json *tree = json_decode(text);
  (void)snprintf(name, sizeof(name), "%zu times '%s' around '%s' is read and written", level_count, opening, middle);
  int failure_count = check_tree_text(name, tree, text);
  failure_count += unit_test_report(name, text != NULL && tree != NULL, "there is a text, and a tree");
  json_destroy(tree);
  allocator_free(text);

  text = write_nested_text(opening, level_count + 1, middle, closing);
  (void)snprintf(name, sizeof(name), "%zu times '%s' around '%s' is refused", level_count + 1, opening, middle);
  failure_count += unit_test_report(name, text != NULL, "there is such a text");

  // json_encode() refuses such a tree too, so only the tree says what json_decode() does.
  tree = json_decode(text);
  failure_count += unit_test_report(name, tree == NULL, "json_decode() gives no tree");
  json_destroy(tree);
  allocator_free(text);
  return failure_count;
}

/**
 * Check the limit for arrays, for objects, and for both in turn.
 *
 * @return int
 *   The number of failures.
 */
static int check_depth_of_texts(void) {
  size_t limit = JSON_MAX_DEPTH;
  int failure_count = check_depth("[", limit, "1", "]");
  failure_count += check_depth("{\"a\":", limit, "1", "}");

  // An empty array or object is a level too.
  failure_count += check_depth("[", limit - 1, "[]", "]");
  failure_count += check_depth("{\"a\":", limit - 1, "{}", "}");
  failure_count += check_depth("[{\"a\":", limit / 2, "1", "}]");

  // What was closed before doesn't count: at the last level, "[[[1]]]" needs three more.
  failure_count += check_depth("[[[[1]]],", limit - 3, "1", "]");
  char *text = write_nested_text("[", VERY_DEEP_TEXT_LEVELS, "", "");
  failure_count += unit_test_report("json_decode()", text != NULL, "there is a text of ten million levels");
  struct json *tree = json_decode(text);
  failure_count += unit_test_report("json_decode()", tree == NULL, "a text of ten million levels is refused");
  json_destroy(tree);
  allocator_free(text);
  return failure_count;
}

/**
 * Check trees that are deeper than their text may be, and that they are freed.
 *
 * @param enum json_type type
 *   The type of the levels: JSON_ARRAY or JSON_OBJECT.
 *
 * @return int
 *   The number of failures.
 */
static int check_depth_of_trees(enum json_type type) {
  const char *levels = (type == JSON_ARRAY) ? "nested arrays" : "nested objects";
  struct json *tree = build_nested_tree(type, JSON_MAX_DEPTH);
  char *text = json_encode(tree);
  int failure_count = unit_test_report(levels, text != NULL, "json_encode() writes as many as json_decode() reads");
  allocator_free(text);
  json_destroy(tree);

  tree = build_nested_tree(type, JSON_MAX_DEPTH + 1);
  failure_count += unit_test_report(levels, tree != NULL, "there is a tree with one level more");
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%s with one level more have no text", levels);
  failure_count += check_tree_text(name, tree, NULL);
  json_destroy(tree);

  tree = build_nested_tree(type, VERY_DEEP_TREE_LEVELS);
  failure_count += unit_test_report(levels, tree != NULL, "json_destroy() frees a million");
  json_destroy(tree);
  return failure_count;
}

/** {@inheritdoc} */
int run_json_limits_unit_tests(void) {
  int failure_count = check_bytes_between_parts();
  failure_count += check_depth_of_texts();
  failure_count += check_depth_of_trees(JSON_ARRAY);
  failure_count += check_depth_of_trees(JSON_OBJECT);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
