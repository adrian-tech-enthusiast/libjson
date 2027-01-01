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
 * @file json_sizes_unit_tests.c
 * @brief The tests of a member that is a list of counts or sizes.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <test.h>
#include "json_sizes_unit_tests.h"
#include "tree_checks.h"

/**
 * Sizes from the smallest to the largest one that is added.
 */
static const size_t sample[] = {0, 1, 42, 1000000, (size_t)JSON_LARGEST_WHOLE - 1, (size_t)JSON_LARGEST_WHOLE};

/**
 * How many they are.
 */
#define SAMPLE_COUNT (sizeof(sample) / sizeof(sample[0]))

/**
 * Check the text of a list, and that both calls read it back.
 *
 * @param size_t count
 *   How many sizes of the sample it has.
 * @param const char *expected
 *   The text of the object.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_list(size_t count, const char *expected) {
  struct json *object = json_object();
  json_add_sizes(object, "list", (count > 0) ? sample : NULL, count);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "json_add_sizes() of %zu sizes", count);
  size_t failure_count = check_tree_text(name, object, expected);

  size_t sizes[SAMPLE_COUNT] = {0};
  double numbers[SAMPLE_COUNT] = {0.0};
  enum json_status sizes_status = json_read_sizes(object, "list", sizes, count, NULL);
  enum json_status numbers_status = json_read_numbers(object, "list", numbers, count, NULL);
  size_t right_count = 0;
  for (size_t i = 0; i < count; i++) {
    double expected_number = (double)sample[i];
    right_count += (sizes[i] == sample[i] && numbers[i] == expected_number) ? 1 : 0;
  }
  json_destroy(&object);
  failure_count += unit_test_report(name, "json_read_sizes() and json_read_numbers() take it", sizes_status == JSON_OK && numbers_status == JSON_OK);
  (void)snprintf(name, sizeof(name), "the sizes that both calls read of %zu", count);
  return failure_count + unit_test_size(name, right_count, count);
}

/**
 * Check that the object has a copy: the sizes of the program can change after the call.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_copy(void) {
  size_t sizes[] = {3, 4};
  struct json *object = json_object();
  json_add_sizes(object, "shape", sizes, 2);
  sizes[0] = 7;
  sizes[1] = 8;
  size_t failure_count = check_tree_text("sizes that change after the call", object, "{\"shape\":[3,4]}");
  json_destroy(&object);
  return failure_count;
}

/**
 * Check a size that no double holds, at each place of a list.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_too_large(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < 3; i++) {
    size_t sizes[] = {5, 6, 7};
    sizes[i] = (size_t)JSON_LARGEST_WHOLE + 1;
    struct json *object = json_object();
    json_add_int(object, "first", 1);
    json_add_sizes(object, "list", sizes, 3);
    json_add_int(object, "last", 2);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "a size that is too large at place %zu", i);
    failure_count += check_remembered_refusal(name, object, JSON_TOO_LARGE, "first:1,last:2");
    json_destroy(&object);
  }
  return failure_count;
}

/**
 * Check json_add_sizes() without sizes, without a name, without the memory and without an object.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_wrong_members(void) {
  struct json *object = json_object();
  json_add_int(object, "first", 1);
  json_add_sizes(object, "list", NULL, 1);
  size_t failure_count = check_remembered_refusal("a count without sizes", object, JSON_BAD_ARGUMENT, "first:1");
  json_destroy(&object);

  object = json_object();
  json_add_sizes(object, NULL, sample, 1);
  failure_count += check_remembered_refusal("sizes without a name", object, JSON_BAD_ARGUMENT, "");
  json_destroy(&object);

  // No size behind the last one is read.
  object = json_object();
  json_add_sizes(object, "list", sample, SIZE_MAX);
  failure_count += check_remembered_refusal("sizes that no memory can hold", object, JSON_NO_MEMORY, "");
  json_destroy(&object);

  // Nothing may be left of them.
  size_t too_large = SIZE_MAX;
  json_add_sizes(NULL, "list", sample, 1);
  json_add_sizes(NULL, "list", NULL, 1);
  json_add_sizes(NULL, "list", &too_large, 1);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_json_sizes_unit_tests(void) {
  size_t failure_count = check_list(0, "{\"list\":[]}");
  failure_count += check_list(1, "{\"list\":[0]}");
  failure_count += check_list(SAMPLE_COUNT, "{\"list\":[0,1,42,1000000,9007199254740990,9007199254740991]}");
  failure_count += check_copy();
  failure_count += check_too_large();
  failure_count += check_wrong_members();
  return failure_count;
}
