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
 * @file json_language_unit_tests.c
 * @brief The tests of numbers in languages with a decimal comma.
 */

#include <stddef.h>
#include <stdio.h>
#include <test.h>
#include <test_surroundings.h>
#include "json_language_unit_tests.h"
#include "tree_checks.h"

/**
 * Check numbers that are read and written again.
 *
 * @param const char *language
 *   The language that is set, for the report.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_right_numbers(const char *language) {
  const char *const documents[] = {"[1.5,2.25]", "[-0.125,{\"a\":2.5}]", "[1.5e+22,0.5]", "[1,5]"};
  const double first_numbers[] = {1.5, -0.125, 1.5e22, 1.0};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(documents) / sizeof(documents[0]); i++) {
    struct json *tree = json_decode(documents[i], NULL);
    const struct json *first = json_find_node_by_index(tree, 0);
    double number = 99.0;
    enum json_status status = json_node_to_double(first, &number);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "%s in %s", documents[i], language);
    failure_count += unit_test_report("the first number", name, status == JSON_OK && number == first_numbers[i]);
    failure_count += check_tree_text(name, tree, documents[i]);
    json_destroy(&tree);
  }
  return failure_count;
}

/**
 * Check what isn't a number of JSON in any language.
 *
 * @param const char *language
 *   The language that is set, for the report.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_wrong_numbers(const char *language) {
  const char *const documents[] = {"[1.2.3]", "[1.]", "[.5]", "[+1.5]", "[1.5e]", "[1.5e999]", "[1.5,,2]"};
  char subject[NAME_SIZE];
  (void)snprintf(subject, sizeof(subject), "a wrong number in %s", language);
  return check_refused_documents(subject, documents, sizeof(documents) / sizeof(documents[0]));
}

/**
 * Check the numbers in the language that is set.
 *
 * @param void *context
 *   Its name for the report, a const char **.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_numbers(void *context) {
  const char *const *name_of_language = context;
  const char *language = *name_of_language;
  size_t failure_count = check_right_numbers(language);
  failure_count += check_wrong_numbers(language);
  struct json *number = json_number(-1.5);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "json_number() in %s", language);
  failure_count += check_tree_text(name, number, "-1.5");
  json_destroy(&number);
  return failure_count;
}

/**
 * Check the numbers in one language.
 *
 * @param const char *language
 *   Its name for setlocale().
 * @param const char *half
 *   How it writes 0.5.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_language(const char *language, const char *half) {
  return unit_test_in_language(language, half, check_numbers, &language);
}

/** {@inheritdoc} */
size_t run_json_language_unit_tests(void) {
  size_t failure_count = check_language("C", "0.5");
  failure_count += check_language("es_ES.utf8", "0,5");
  failure_count += check_language("de_DE.utf8", "0,5");
  return failure_count;
}
