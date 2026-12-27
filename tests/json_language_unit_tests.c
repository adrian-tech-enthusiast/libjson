/**
 * @file json_language_unit_tests.c
 * @brief The tests of numbers in languages with a decimal comma.
 */

#include <locale.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <test.h>
#include "json_language_unit_tests.h"
#include "tree_checks.h"

/**
 * Room for one short number.
 */
#define NUMBER_SIZE 16

/**
 * Check numbers that are read and written again.
 *
 * @return int
 *   The number of failures.
 */
static int check_right_numbers(void) {
  const char *const documents[] = {"[1.5,2.25]", "[-0.125,{\"a\":2.5}]", "[1.5e+22,0.5]", "[1,5]"};
  const double first_numbers[] = {1.5, -0.125, 1.5e22, 1.0};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(documents) / sizeof(documents[0]); i++) {
    struct json *tree = json_decode(documents[i]);
    const struct json *first = json_find_node_by_index(tree, 0);
    double number = 99.0;
    int status = json_node_to_double(first, &number);
    failure_count += unit_test_report("the first number", status == 0 && number == first_numbers[i], documents[i]);
    failure_count += check_tree_text(documents[i], tree, documents[i]);
    json_destroy(tree);
  }
  return failure_count;
}

/**
 * Check what isn't a number of JSON in any language.
 *
 * @return int
 *   The number of failures.
 */
static int check_wrong_numbers(void) {
  const char *const documents[] = {"[1.2.3]", "[1.]", "[.5]", "[+1.5]", "[1.5e]", "[1.5e999]", "[1.5,,2]"};
  return check_refused_documents(documents, sizeof(documents) / sizeof(documents[0]));
}

/**
 * Check the numbers in one language.
 *
 * @param const char *language
 *   Its name for setlocale().
 * @param const char *half
 *   How it writes 0.5.
 *
 * @return int
 *   The number of failures; 0 when the machine doesn't have the language.
 */
static int check_language(const char *language, const char *half) {
  if (setlocale(LC_ALL, language) == NULL) {
    printf("[Skipped] This machine doesn't have the language %s.\n", language);
    return 0;
  }

  printf("  The language is %s.\n", language);
  // A language with another sign than the expected one would prove nothing.
  char sample[NUMBER_SIZE];
  (void)snprintf(sample, sizeof(sample), "%.1f", 0.5);
  int failure_count = unit_test_text("the decimal sign of the language", sample, half);
  failure_count += check_right_numbers();
  failure_count += check_wrong_numbers();
  struct json *number = json_number(-1.5);
  failure_count += check_tree_text("json_number()", number, "-1.5");
  json_destroy(number);
  (void)setlocale(LC_ALL, "C"); // It never fails for "C".
  return failure_count;
}

/** {@inheritdoc} */
int run_json_language_unit_tests(void) {
  int failure_count = check_language("C", "0.5");
  failure_count += check_language("es_ES.utf8", "0,5");
  failure_count += check_language("de_DE.utf8", "0,5");
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
