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
 * @file json_number_text_unit_tests.c
 * @brief The tests with random numbers that are written and read again.
 */

#include <math.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <prng.h>
#include <test.h>
#include <test_surroundings.h>
#include "json_number_text_unit_tests.h"
#include "tree_checks.h"

/**
 * How many random numbers are tried in each of the two languages, so 1,000,000 in all, and how many
 * of them stand in one text.
 */
#define NUMBER_COUNT 500000
#define TEXT_NUMBER_COUNT 1000

/**
 * Draw a number of any size: each double that is finite can come.
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return double
 *   The number.
 */
static double draw_any_number(struct prng *prng) {
  double number = NAN;
  while (!isfinite(number)) {
    uint64_t bits = prng_next(prng);
    memcpy(&number, &bits, sizeof(number));
  }
  return number;
}

/**
 * Draw a number as a person types it, with up to 9 digits and up to 6 decimals.
 *
 * @param struct prng *prng
 *   The generator.
 *
 * @return double
 *   The number.
 */
static double draw_typed_number(struct prng *prng) {
  const double divisors[] = {1.0, 1e1, 1e2, 1e3, 1e4, 1e5, 1e6};
  uint64_t position = prng_next_below(prng, sizeof(divisors) / sizeof(divisors[0]));
  uint64_t digits = prng_next_below(prng, 1000000000);
  return (double)digits / divisors[position];
}

/**
 * Write numbers as a text, read it, and count the ones that don't come back.
 *
 * @param const double *numbers
 *   The numbers.
 * @param size_t count
 *   How many there are.
 *
 * @return size_t
 *   How many have another bit, or are missing.
 */
static size_t count_changed(const double *numbers, size_t count) {
  struct json *written = json_numbers(numbers, count);
  char *text = json_encode(written, NULL);
  json_destroy(&written);
  struct json *read_again = json_decode(text, NULL);
  allocator_free(text);

  size_t changed_count = count;
  const struct json *node = json_first_child(read_again);
  for (size_t i = 0; i < count && node != NULL; i++) {
    double number = 0.0;
    enum json_status status = json_node_to_double(node, &number);
    if (status == JSON_OK && unit_test_is_same_number(number, numbers[i])) {
      changed_count--;
    }
    node = json_next(node);
  }
  json_destroy(&read_again);
  return changed_count;
}

/**
 * Write and read random numbers in the language that is set: half of them of any size, and half
 * as a person types them.
 *
 * @param void *context
 *   The name of the language for the report, a const char **.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_random_numbers(void *context) {
  const char *const *language = context;

  // It starts with the same number in each run, so that a failure comes back.
  struct prng prng = prng_start(1);
  size_t changed_count = 0;
  for (size_t i = 0; i < NUMBER_COUNT; i += TEXT_NUMBER_COUNT) {
    double numbers[TEXT_NUMBER_COUNT];
    for (size_t k = 0; k < TEXT_NUMBER_COUNT; k++) {
      numbers[k] = (k % 2 == 0) ? draw_any_number(&prng) : draw_typed_number(&prng);
    }
    changed_count += count_changed(numbers, TEXT_NUMBER_COUNT);
  }
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%d random numbers in %s that came back with another bit", NUMBER_COUNT, *language);
  return unit_test_size(name, changed_count, 0);
}

/** {@inheritdoc} */
size_t run_json_number_text_unit_tests(void) {
  const char *language = "C";
  size_t failure_count = unit_test_in_language(language, "0.5", check_random_numbers, &language);
  language = "es_ES.utf8";
  return failure_count + unit_test_in_language(language, "0,5", check_random_numbers, &language);
}
