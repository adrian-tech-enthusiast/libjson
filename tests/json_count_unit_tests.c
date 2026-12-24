#include <stdio.h>
#include <stdlib.h>
#include <test.h>
#include "../include/json.h"
#include "json_count_unit_tests.h"

/**
 * One JSON text with a node in it, and the number of elements of that node.
 */
struct count_case {
  /**
   * The text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The path of the node, or NULL for the whole text.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * The number of its elements or entries.
   *
   * @var size_t expected.
   */
  size_t expected;
};

/**
 * Count in texts that json_decode() read.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_decoded_texts(void) {
  const struct count_case cases[] = {
    {"[]", NULL, 0},
    {"[4]", NULL, 1},
    {"[4,8,15]", NULL, 3},
    {"[null,1,null]", NULL, 3},
    {"[[1,2,3],[4]]", NULL, 2},
    {"{\"a\":[[1,2,3],[4],{}]}", "a", 3},
    {"[{\"a\":1,\"b\":2},{}]", NULL, 2},
    {"{}", NULL, 0},
    {"{\"a\":1}", NULL, 1},
    {"{\"a\":1,\"b\":[1,2,3]}", NULL, 2},
    {"{\"a\":{\"b\":1,\"c\":2,\"d\":3},\"e\":4}", "a", 3},
    {"{\"a\":{}}", "a", 0},
    {"\"text\"", NULL, 0},
    {"42", NULL, 0},
    {"true", NULL, 0},
    {"null", NULL, 0}
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct json *tree = json_decode(cases[i].text);
    const struct json *node = tree;
    if (cases[i].path != NULL) {
      node = json_find_node(tree, cases[i].path, '.');
    }
    // A text that couldn't be read would give 0 too.
    if (node == NULL) {
      failures += unit_test_report("json_find_node()", 0, cases[i].text);
    }
    const size_t count = json_count(node);
    failures += unit_test_report("json_count()", count == cases[i].expected, cases[i].text);
    json_destroy(tree);
  }
  return failures;
}

/**
 * Count while a container grows.
 *
 * @param struct json *container
 *   An empty array or an empty object. The function destroys it.
 * @param const char *name
 *   What it is.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_growing_container(struct json *container, const char *name) {
  if (container == NULL) {
    return unit_test_report(name, 0, "there is a container");
  }
  int failures = 0;
  for (size_t expected = 0; expected <= 3; expected++) {
    const size_t count = json_count(container);
    char case_name[64];
    const int length = snprintf(case_name, sizeof(case_name), "%s, with %zu entries", name, expected);
    failures += (length < 0 || (size_t)length >= sizeof(case_name)) ? 1 : 0;
    failures += unit_test_value(case_name, (double)count, (double)expected, 0.0);
    // An object takes a member, and an array takes a value.
    struct json *entry = (container->type == JSON_OBJECT) ? json_object_number("a", 1.0) : json_null();
    if (json_push(container, entry) != 0) {
      json_destroy(entry);
      failures++;
    }
  }
  json_destroy(container);
  return failures;
}

/**
 * Count an object that begins with its first entry, and what this entry holds.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_built_member(void) {
  struct json *member = json_object("a", NULL);
  struct json *first = json_object_number("b", 1.0);
  struct json *second = json_object_number("c", 2.0);
  int push_failures = json_push(member, first);
  push_failures += json_push(member, second);
  const size_t outer_count = json_count(member);
  const struct json *inner = json_find_node(member, "a", '.');
  const size_t inner_count = json_count(inner);
  json_destroy(member);
  int failures = unit_test_report("json_count()", outer_count == 1, "an object made by json_object()");
  failures += unit_test_report("json_count()", inner_count == 2, "the object inside it");
  return failures + push_failures;
}

/** {@inheritdoc} */
int run_json_count_unit_tests(void) {
  // Every check runs, also after one that failed.
  int failures = check_decoded_texts();
  struct json *array = json_array();
  failures += check_growing_container(array, "an array that grows");
  struct json *object = json_empty_object();
  failures += check_growing_container(object, "an object that grows");
  failures += check_built_member();
  const size_t count = json_count(NULL);
  failures += unit_test_report("json_count()", count == 0, "NULL");
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
