#include <locale.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/json.h"
#include "json_language_unit_tests.h"

/**
 * Room for the text of 0.5 in each language.
 */
#define SAMPLE_SIZE 16

/**
 * One JSON text with the number of its first element.
 */
struct number_text {
  /**
   * The text: an array with a number first. json_encode() writes it the same way.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The first number.
   *
   * @var double first_number.
   */
  double first_number;
};

/**
 * Check that a tree gives a text.
 *
 * @param struct json *tree
 *   The tree, or NULL when it couldn't be made.
 * @param const char *expected
 *   The text.
 *
 * @return int
 *   1 when json_encode() gives the text, otherwise 0.
 */
static int is_encoded_as(struct json *tree, const char *expected) {
  char *text = json_encode(tree);
  if (text == NULL) {
    return 0;
  }
  const int difference = strcmp(text, expected);
  allocator_free(text);
  return (difference == 0) ? 1 : 0;
}

/**
 * Decode texts with numbers, and encode them again.
 *
 * In the last text, the comma stands between two numbers, and is no decimal sign.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_texts(const char *language) {
  const struct number_text texts[] = {
    {"[1.5,2.25]", 1.5},
    {"[-0.125,{\"a\":2.5}]", -0.125},
    {"[1.5e+22,0.5]", 1.5e22},
    {"[1,5]", 1.0}
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    struct json *tree = json_decode(texts[i].text);
    double first_number = 0.0;
    const struct json *first = json_find_node_by_index(tree, 0);
    const int status = json_node_to_double(first, &first_number);
    const int is_same = is_encoded_as(tree, texts[i].text);
    json_destroy(tree);
    printf("  %s begins with %g\n", texts[i].text, first_number);
    failures += unit_test_report(language, status == 0 && first_number == texts[i].first_number, "the number is read with a point");
    failures += unit_test_report(language, is_same, "the text comes back");
  }
  return failures;
}

/**
 * Decode texts whose number can be read in part only.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_refused_texts(const char *language) {
  const char *texts[] = {"[1.2.3]", "[1.]", "[.5]", "[+1.5]", "[1.5e]", "[1.5e999]", "[1.5,,2]"};
  int failures = 0;
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    struct json *tree = json_decode(texts[i]);
    printf("  %s\n", texts[i]);
    failures += unit_test_report(language, tree == NULL, "a number that isn't JSON is refused");
    json_destroy(tree);
  }
  return failures;
}

/**
 * Write a number into a string, and read it back.
 *
 * @param const char *language
 *   The language that the program has now.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_number_string(const char *language) {
  struct json *node = json_number_string(-1.5);
  long double number = 0.0L;
  const int status = json_node_to_long_double(node, &number);
  // The string has more decimals, so only its first four characters are compared.
  const int has_point = (node != NULL && strncmp(node->value, "-1.5", 4) == 0);
  json_destroy(node);
  int failures = unit_test_report(language, has_point, "json_number_string() writes a point");
  failures += unit_test_report(language, status == 0 && number == -1.5L, "json_node_to_long_double() reads it back");

  struct json *with_comma = json_string("1,5");
  const int refused = json_node_to_long_double(with_comma, &number);
  json_destroy(with_comma);
  failures += unit_test_report(language, refused == 1, "json_node_to_long_double() refuses a comma");
  return failures;
}

/** {@inheritdoc} */
int run_json_language_unit_tests(void) {
  const char *languages[] = {"C", "es_ES.utf8", "de_DE.utf8"};
  // How printf() writes 0.5 in each language.
  const char *halves[] = {"0.5", "0,5", "0,5"};
  int failures = 0;
  for (size_t i = 0; i < sizeof(languages) / sizeof(languages[0]); i++) {
    if (setlocale(LC_ALL, languages[i]) == NULL) {
      printf("[Skipped] This machine doesn't have the language %s.\n", languages[i]);
      continue;
    }
    // A language with another sign than the expected one would prove nothing.
    char sample[SAMPLE_SIZE];
    (void)snprintf(sample, sizeof(sample), "%.1f", 0.5);
    const int difference = strcmp(sample, halves[i]);
    failures += unit_test_report(languages[i], difference == 0, "the language has the decimal sign that this test needs");
    failures += check_texts(languages[i]);
    failures += check_refused_texts(languages[i]);
    failures += check_number_string(languages[i]);
  }
  // Every program starts in this language, and the tests after this one need it.
  (void)setlocale(LC_ALL, "C");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
