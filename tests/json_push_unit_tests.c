#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/json.h"
#include "json_push_unit_tests.h"

/**
 * The number of children in the long array. Walking to the end for each new one
 * would take five thousand million steps.
 */
#define LONG_ARRAY_LENGTH 100000

/**
 * Compares the text of a tree with the expected one.
 *
 * @param struct json *object
 *   The tree.
 * @param const char *expected
 *   The JSON text that it must give.
 *
 * @return int
 *   1 when both are the same, otherwise 0.
 */
static int encodes_to(struct json *object, const char *expected) {
  char *encoded = json_encode(object);
  if (encoded == NULL) {
    return 0;
  }
  const int is_same = (strcmp(encoded, expected) == 0);
  if (is_same == 0) {
    printf("  expected %s, got %s\n", expected, encoded);
  }
  allocator_free(encoded);
  return is_same;
}

/**
 * Pushes nothing, and pushes into nothing.
 *
 * @return int
 *   The number of failures.
 */
static int check_missing_nodes(void) {
  struct json *array = json_array();
  struct json *number = json_number(1);
  int failure_count = 0;
  int status = json_push(array, NULL);
  int is_unchanged = encodes_to(array, "[]");
  failure_count += unit_test_report("json_push()", status == 1 && is_unchanged == 1, "no child is refused by an empty array");
  status = json_push(NULL, number);
  failure_count += unit_test_report("json_push()", status == 1, "no container is refused");
  status = json_push(array, number);
  const int is_known = (array != NULL && array->last_child == number);
  failure_count += unit_test_report("json_push()", status == 0 && is_known == 1, "the first child is accepted, and is the last one too");
  status = json_push(array, NULL);
  is_unchanged = encodes_to(array, "[1]");
  failure_count += unit_test_report("json_push()", status == 1 && is_unchanged == 1, "no child is refused by an array that has one");
  json_destroy(array);
  return failure_count;
}

/**
 * Pushes a number into each type of node that holds no children.
 *
 * @return int
 *   The number of failures.
 */
static int check_wrong_containers(void) {
  struct json *containers[] = {json_string("ab"), json_number(1.5), json_bool(1), json_null()};
  const char *texts[] = {"\"ab\"", "1.5", "true", "null"};
  const char *descriptions[] = {"a string takes no child", "a number takes no child", "a boolean takes no child", "a null takes no child"};
  int failure_count = 0;
  for (int i = 0; i < 4; i++) {
    struct json *child = json_number(7);
    const int status = json_push(containers[i], child);
    const int is_unchanged = encodes_to(containers[i], texts[i]);
    failure_count += unit_test_report("json_push()", status == 1 && is_unchanged == 1, descriptions[i]);
    // A refused child is still the caller's.
    if (status == 1) {
      json_destroy(child);
    }
    json_destroy(containers[i]);
  }
  return failure_count;
}

/**
 * Hands a list of one item, and no items of the same list, to a container.
 */
struct list_case {
  /**
   * The container's JSON text.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The number of items to add: the list holds one.
   *
   * @var int size.
   */
  int size;

  /**
   * What json_push_multiple() must return.
   *
   * @var int expected_status.
   */
  int expected_status;

  /**
   * The container's text afterwards.
   *
   * @var const char *expected_text.
   */
  const char *expected_text;

  /**
   * What the case shows.
   *
   * @var const char *description.
   */
  const char *description;
};

/**
 * Adds one item, no item and a number of items below 0 to each type of node.
 *
 * @return int
 *   The number of failures.
 */
static int check_list_sizes(void) {
  const struct list_case cases[] = {
    {"[1]", 1, 0, "[1,7]", "an array takes one item"},
    {"[1]", 0, 0, "[1]", "an array takes no items"},
    {"[1]", -1, 0, "[1]", "a size below 0 adds nothing to an array"},
    {"{}", 0, 0, "{}", "an object takes no items"},
    {"{}", -1, 0, "{}", "a size below 0 adds nothing to an object"},
    {"\"ab\"", 1, 1, "\"ab\"", "a string refuses one item"},
    {"\"ab\"", 0, 1, "\"ab\"", "a string refuses a list of no items"},
    {"\"ab\"", -1, 1, "\"ab\"", "a string refuses a size below 0"},
    {"1.5", 1, 1, "1.5", "a number refuses one item"},
    {"1.5", 0, 1, "1.5", "a number refuses a list of no items"},
    {"true", 1, 1, "true", "a boolean refuses one item"},
    {"true", 0, 1, "true", "a boolean refuses a list of no items"},
    {"null", 1, 1, "null", "a null refuses one item"},
    {"null", 0, 1, "null", "a null refuses a list of no items"}
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    struct json *container = json_decode(cases[i].text);
    struct json *items[] = {json_number(7)};
    const int status = json_push_multiple(container, items, cases[i].size);
    const int is_right = encodes_to(container, cases[i].expected_text);
    failure_count += unit_test_report("json_push_multiple()", status == cases[i].expected_status && is_right == 1, cases[i].description);
    // Only an item that was added belongs to the container.
    if (status == 1 || cases[i].size < 1) {
      json_destroy(items[0]);
    }
    json_destroy(container);
  }
  return failure_count;
}

/**
 * Checks the links between three children.
 *
 * @return int
 *   The number of failures.
 */
static int check_links(void) {
  struct json *array = json_array();
  struct json *first = json_number(1);
  struct json *second = json_number(2);
  struct json *third = json_number(3);
  int refused_count = json_push(array, first);
  refused_count += json_push(array, second);
  refused_count += json_push(array, third);
  if (refused_count != 0) {
    json_destroy(array);
    return unit_test_report("json_push()", 0, "three children are added");
  }
  int failure_count = 0;
  const int goes_forward = (array->value == first && first->next == second && second->next == third);
  failure_count += unit_test_report("json_push()", goes_forward == 1 && third->next == NULL, "each child leads to the next one");
  const int goes_back = (third->prev == second && second->prev == first && first->prev == NULL);
  failure_count += unit_test_report("json_push()", goes_back, "each child leads to the one before it");
  failure_count += unit_test_report("json_push()", array->last_child == third, "the array knows its last child");
  json_destroy(array);
  return failure_count;
}

/**
 * Adds two children to an array that json_decode() made.
 *
 * @return int
 *   The number of failures.
 */
static int check_decoded_array(void) {
  struct json *array = json_decode("[1,2,3]");
  struct json *fourth = json_number(4);
  struct json *fifth = json_number(5);
  int refused_count = json_push(array, fourth);
  refused_count += json_push(array, fifth);
  const int is_right = encodes_to(array, "[1,2,3,4,5]");
  json_destroy(array);
  return unit_test_report("json_push()", refused_count == 0 && is_right == 1, "a decoded array takes more children at its end");
}

/**
 * Adds a child that has a sibling already, and another child after both.
 *
 * @return int
 *   The number of failures.
 */
static int check_child_with_sibling(void) {
  struct json *array = json_array();
  struct json *first = json_number(1);
  struct json *second = json_number(2);
  struct json *third = json_number(3);
  if (first == NULL || second == NULL) {
    json_destroy(array);
    return unit_test_report("json_push()", 0, "two numbers are created");
  }
  first->next = second;
  second->prev = first;
  int refused_count = json_push(array, first);
  refused_count += json_push(array, third);
  const int is_right = encodes_to(array, "[1,2,3]");
  json_destroy(array);
  return unit_test_report("json_push()", refused_count == 0 && is_right == 1, "a child brings its siblings, and the next one comes after them");
}

/**
 * Takes the last child out by hand, as a program can, and adds another one.
 *
 * @return int
 *   The number of failures.
 */
static int check_chain_changed_by_hand(void) {
  struct json *array = json_decode("[1,2]");
  struct json *third = json_number(3);
  struct json *fourth = json_number(4);
  int refused_count = json_push(array, third);
  if (refused_count != 0) {
    json_destroy(array);
    return unit_test_report("json_push()", 0, "a third child is added");
  }
  // The header asks for last_child to be NULL after such a change.
  third->prev->next = NULL;
  third->prev = NULL;
  json_destroy(third);
  array->last_child = NULL;
  refused_count += json_push(array, fourth);
  const int is_right = encodes_to(array, "[1,2,4]");
  json_destroy(array);
  return unit_test_report("json_push()", refused_count == 0 && is_right == 1, "the end is found again after a change by hand");
}

/**
 * Builds a long array and checks the order of its children.
 *
 * @return int
 *   The number of failures.
 */
static int check_long_array(void) {
  struct json *array = json_array();
  int refused_count = 0;
  for (int i = 0; i < LONG_ARRAY_LENGTH; i++) {
    struct json *number = json_number(i);
    refused_count += json_push(array, number);
  }
  if (refused_count != 0) {
    json_destroy(array);
    return unit_test_report("json_push()", 0, "100,000 children are added");
  }
  int position = 0;
  const struct json *child = (const struct json *)array->value;
  while (child != NULL && *(const double *)child->value == (double)position) {
    child = child->next;
    position++;
  }
  json_destroy(array);
  return unit_test_report("json_push()", position == LONG_ARRAY_LENGTH, "100,000 children stand in their order");
}

/** {@inheritdoc} */
int run_json_push_unit_tests(void) {
  int (*checks[])(void) = {
    check_missing_nodes,
    check_wrong_containers,
    check_list_sizes,
    check_links,
    check_decoded_array,
    check_child_with_sibling,
    check_chain_changed_by_hand,
    check_long_array
  };
  const size_t check_count = sizeof(checks) / sizeof(checks[0]);
  int failure_count = 0;
  for (size_t i = 0; i < check_count; i++) {
    failure_count += checks[i]();
  }
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
