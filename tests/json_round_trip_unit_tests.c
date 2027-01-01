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
 * @file json_round_trip_unit_tests.c
 * @brief The tests with random trees and random texts.
 */

#include <ctype.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <prng.h>
#include <test.h>
#include "json_round_trip_unit_tests.h"
#include "tree_checks.h"

/**
 * How many random trees are tried, how many texts with one other character, and how many texts
 * of random parts.
 */
#define TREE_COUNT 50
#define TEXT_COUNT 200
#define PARTS_TEXT_COUNT 2000

/**
 * The most levels of a random tree below its root, and the most children of a node.
 */
#define MOST_LEVELS 4
#define MOST_CHILDREN 3

/**
 * The most characters of a random string in a tree, the most parts of a random text, and room
 * for that text: no part has more than five characters.
 */
#define MOST_STRING_CHARACTERS 8
#define MOST_PARTS 6
#define PARTS_TEXT_SIZE 32

/**
 * The first printable character of ASCII, and how many there are.
 */
#define FIRST_PRINTABLE 32
#define PRINTABLE_COUNT 95

/**
 * What became of a text.
 */
enum reading {

  /**
   * It was refused.
   */
  READING_REFUSED,

  /**
   * It gave a tree that is the same after it was written and read.
   */
  READING_KEPT,

  /**
   * It gave another tree.
   */
  READING_WRONG,

  /**
   * How many answers there are.
   */
  READING_COUNT,
};

/**
 * Write random printable characters.
 *
 * @param struct prng *prng
 *   The generator.
 * @param char *text
 *   Receives them, with a zero byte behind them.
 * @param size_t most_characters
 *   Their greatest number.
 */
static void fill_random_text(struct prng *prng, char *text, size_t most_characters) {
  size_t length = prng_next_below(prng, most_characters + 1);
  for (size_t i = 0; i < length; i++) {
    text[i] = (char)(FIRST_PRINTABLE + prng_next_below(prng, PRINTABLE_COUNT));
  }
  text[length] = '\0';
}

/**
 * Draw a number: a special one, or one with up to six decimals. The library writes each of
 * them so that it is the same number when it is read.
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return double
 *   The number.
 */
static double draw_number(struct prng *prng) {
  const double special_numbers[] = {0.0, -0.0, 1.0, -1.0, 0.5, 0.1, 2.5, 100.0, 1e300, 1e-300};
  if (prng_next_below(prng, 3) == 0) {
    uint64_t position = prng_next_below(prng, sizeof(special_numbers) / sizeof(special_numbers[0]));
    return special_numbers[position];
  }

  const double divisors[] = {1.0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6};
  uint64_t position = prng_next_below(prng, sizeof(divisors) / sizeof(divisors[0]));
  uint64_t digits = prng_next_below(prng, 10000);
  double sign = (prng_next_below(prng, 2) == 0) ? -1.0 : 1.0;
  return sign * (double)digits / divisors[position];
}

/**
 * Build a random node that has no children.
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return struct json*
 *   The node, or NULL when the memory is missing.
 */
static struct json* build_random_value(struct prng *prng) {
  uint64_t kind = prng_next_below(prng, 4);
  if (kind == 0) {
    char text[MOST_STRING_CHARACTERS + 1];
    fill_random_text(prng, text, MOST_STRING_CHARACTERS);
    return json_string(text);
  }
  if (kind == 1) {
    double number = draw_number(prng);
    return json_number(number);
  }
  if (kind == 2) {
    int is_true = (int)prng_next_below(prng, 2);
    return json_bool(is_true);
  }
  return json_null();
}

/**
 * Build a random tree.
 *
 * @param struct prng *prng
 *   The generator.
 * @param int level_count
 *   The most levels below its root. With 0, it is a value without children.
 *
 * @return struct json*
 *   The tree, which json_destroy() frees. NULL when a node couldn't be added.
 */
static struct json* build_random_tree(struct prng *prng, int level_count) {
  uint64_t kind = prng_next_below(prng, 3);
  if (level_count == 0 || kind == 0) {
    return build_random_value(prng);
  }

  struct json *tree = (kind == 1) ? json_array() : json_object();
  uint64_t child_count = prng_next_below(prng, MOST_CHILDREN + 1);
  for (uint64_t i = 0; i < child_count; i++) {
    char key[MOST_STRING_CHARACTERS + 1];
    fill_random_text(prng, key, MOST_STRING_CHARACTERS);
    struct json *child = build_random_tree(prng, level_count - 1);
    int status = (kind == 1) ? json_array_add(tree, child) : json_object_add(tree, key, child);
    if (status != 0) {
      json_destroy(tree);
      return NULL;
    }
  }
  return tree;
}

/**
 * Write the text of a random tree.
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(). NULL when the memory is missing.
 */
static char* write_random_tree(struct prng *prng) {
  struct json *tree = build_random_tree(prng, MOST_LEVELS);
  char *text = json_encode(tree);
  json_destroy(tree);
  return text;
}

/**
 * Check that a text with random white space on both sides gives the same tree.
 *
 * @param struct prng *prng
 *   The generator.
 * @param const char *text
 *   What json_encode() wrote of a tree.
 * @param int number
 *   The number of the tree, for the report.
 *
 * @return size_t
 *   0 when it does; otherwise 1.
 */
static size_t check_white_space_around(struct prng *prng, const char *text, int number) {
  const char *const spaces[] = {"", " ", "\t", "\n", "\r"};
  uint64_t first = prng_next_below(prng, sizeof(spaces) / sizeof(spaces[0]));
  uint64_t last = prng_next_below(prng, sizeof(spaces) / sizeof(spaces[0]));
  char *longer_text = join_texts(spaces[first], text, spaces[last]);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "the random tree %d with white space around its text", number);
  size_t failure_count = check_document(name, longer_text, text);
  allocator_free(longer_text);
  return failure_count;
}

/**
 * Check that a text with one more visible character is refused.
 *
 * @param struct prng *prng
 *   The generator.
 * @param const char *text
 *   What json_encode() wrote of a tree.
 * @param int number
 *   The number of the tree, for the report.
 *
 * @return size_t
 *   0 when it is; otherwise 1.
 */
static size_t check_character_behind(struct prng *prng, const char *text, int number) {
  const char character[] = {(char)(FIRST_PRINTABLE + 1 + prng_next_below(prng, PRINTABLE_COUNT - 1)), '\0'};
  unsigned char last_character = (unsigned char)text[strlen(text) - 1];
  if (isdigit(last_character) && isdigit((unsigned char)character[0])) {
    return 0; // Together they are another number.
  }

  char *longer_text = join_texts(text, character, "");
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "the random tree %d with one more character", number);
  size_t failure_count = unit_test_report(name, "there is such a text", longer_text != NULL);
  failure_count += check_document(name, longer_text, NULL);
  allocator_free(longer_text);
  return failure_count;
}

/**
 * Check random trees.
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_random_trees(struct prng *prng) {
  size_t failure_count = 0;
  for (int i = 0; i < TREE_COUNT; i++) {
    char *text = write_random_tree(prng);
    if (text == NULL) {
      return failure_count + unit_test_report("json_encode()", "a random tree has a text", false);
    }

    failure_count += check_white_space_around(prng, text, i);
    failure_count += check_character_behind(prng, text, i);
    allocator_free(text);
  }
  return failure_count;
}

/**
 * Read a text, and look what became of it.
 *
 * @param const char *text
 *   The text.
 *
 * @return enum reading
 *   The answer.
 */
static enum reading read_text(const char *text) {
  struct json *tree = json_decode(text);
  if (tree == NULL) {
    return READING_REFUSED;
  }

  int is_same = is_same_after_reading(tree);
  json_destroy(tree);
  return (is_same != 0) ? READING_KEPT : READING_WRONG;
}

/**
 * Report how many texts became what. Without refused and kept ones, the check would say
 * nothing.
 *
 * @param const char *subject
 *   What the texts are, for the report.
 * @param const int counts[READING_COUNT]
 *   The number of texts for each answer.
 *
 * @return size_t
 *   0 when none is read in a wrong way, and there are some of both kinds; otherwise 1.
 */
static size_t report_readings(const char *subject, const int counts[READING_COUNT]) {
  printf("  Of the %s, %d are refused, and %d are kept.\n", subject, counts[READING_REFUSED], counts[READING_KEPT]);
  int has_both = counts[READING_REFUSED] > 0 && counts[READING_KEPT] > 0;
  return unit_test_report(subject, "each one is refused or kept", has_both != 0 && counts[READING_WRONG] == 0);
}

/**
 * Check texts of random parts, such as a bracket, a comma and a number.
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return size_t
 *   0 when none is read in a wrong way, and there are some of both kinds; otherwise 1.
 */
static size_t check_random_texts(struct prng *prng) {
  const char *const parts[] = {"[", "]", "{", "}", ",", ":", "\"a\"", "-1.5", "20", "true", "false", "null", " "};
  int counts[READING_COUNT] = {0};
  for (int i = 0; i < PARTS_TEXT_COUNT; i++) {
    char text[PARTS_TEXT_SIZE] = "";
    uint64_t part_count = prng_next_below(prng, MOST_PARTS + 1);
    size_t length = 0;
    for (uint64_t k = 0; k < part_count; k++) {
      uint64_t part = prng_next_below(prng, sizeof(parts) / sizeof(parts[0]));
      length += (size_t)snprintf(&text[length], sizeof(text) - length, "%s", parts[part]);
    }
    enum reading reading = read_text(text);
    counts[reading]++;
  }
  return report_readings("texts of random parts", counts);
}

/**
 * Check the texts of random trees in which one character is another one. Some are still right.
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return size_t
 *   0 when none is read in a wrong way, and there are some of both kinds; otherwise 1.
 */
static size_t check_changed_texts(struct prng *prng) {
  int counts[READING_COUNT] = {0};
  for (int i = 0; i < TEXT_COUNT; i++) {
    char *text = write_random_tree(prng);
    if (text == NULL) {
      return unit_test_report("json_encode()", "a random tree has a text", false);
    }

    size_t length = strlen(text);
    uint64_t place = prng_next_below(prng, length);
    text[place] = (char)(FIRST_PRINTABLE + prng_next_below(prng, PRINTABLE_COUNT));
    enum reading reading = read_text(text);
    counts[reading]++;
    allocator_free(text);
  }
  return report_readings("texts with one other character", counts);
}

/** {@inheritdoc} */
size_t run_json_round_trip_unit_tests(void) {
  // It starts with the same number in each run, so that a failure comes back.
  struct prng *prng = prng_create(1);
  if (prng == NULL) {
    return unit_test_report("prng_create()", "there is a generator", false);
  }

  size_t failure_count = check_random_trees(prng);
  failure_count += check_random_texts(prng);
  failure_count += check_changed_texts(prng);
  prng_destroy(prng);
  return failure_count;
}
