#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/json.h"
#include "json_array_member_unit_tests.h"

/**
 * Prints the result of one check.
 *
 * @param int is_right
 *   1 when the check passed, otherwise 0.
 * @param const char *name
 *   What was checked.
 *
 * @return int
 *   The number of failures: 0 or 1.
 */
static int report(int is_right, const char *name) {
  printf("[%s] %s\n", (is_right == 1) ? "Passed" : "Failed", name);
  return (is_right == 1) ? 0 : 1;
}

/**
 * Checks the text of an array, and that it counts as many elements as the array that
 * json_decode() makes of this text.
 *
 * @param struct json *array
 *   The array.
 * @param const char *expected
 *   The text.
 *
 * @return int
 *   1 when both are right, otherwise 0.
 */
static int is_array(struct json *array, const char *expected) {
  char *text = json_encode(array);
  const int difference = (text == NULL) ? 1 : strcmp(text, expected);
  if (difference != 0) {
    printf("  expected %s, got %s\n", expected, (text == NULL) ? "no text" : text);
  }
  allocator_free(text);
  struct json *decoded = json_decode(expected);
  const size_t count = json_count(array);
  const size_t expected_count = json_count(decoded);
  json_destroy(decoded);
  return (difference == 0 && count == expected_count) ? 1 : 0;
}

/**
 * Reads the number of a member that lies in an element of an array.
 *
 * @param struct json *array
 *   The array.
 * @param int index
 *   The index of the element.
 * @param const char *key
 *   The key of the member.
 *
 * @return double
 *   The number, or -1 when it isn't there.
 */
static double read_member(struct json *array, int index, const char *key) {
  struct json *element = json_find_node_by_index(array, index);
  const struct json *node = json_find_node(element, key, '.');
  double number = -1.0;
  (void)json_node_to_double(node, &number);
  return number;
}

/**
 * Pushes two members into an array.
 *
 * @return int
 *   The number of failures.
 */
static int check_two_members(void) {
  struct json *array = json_array();
  struct json *first = json_object_number("x", 1);
  struct json *second = json_object_number("y", 2);
  int refused_count = json_push(array, first);
  refused_count += json_push(array, second);
  int is_right = is_array(array, "[{\"x\":1},{\"y\":2}]");
  int failures = report(refused_count == 0 && is_right == 1, "two members are two objects");
  const double x = read_member(array, 0, "x");
  const double y = read_member(array, 1, "y");
  const double other = read_member(array, 0, "y");
  is_right = (x == 1.0 && y == 2.0 && other == -1.0);
  failures += report(is_right, "each member is found in its own element");
  json_destroy(array);
  return failures;
}

/**
 * Pushes a member between two values.
 *
 * @return int
 *   The number of failures.
 */
static int check_member_and_values(void) {
  struct json *array = json_array();
  struct json *number = json_number(1);
  struct json *member = json_object_string("x", "a");
  struct json *object = json_empty_object();
  int refused_count = json_push(array, number);
  refused_count += json_push(array, member);
  refused_count += json_push(array, object);
  const int is_right = is_array(array, "[1,{\"x\":\"a\"},{}]");
  json_destroy(array);
  return report(refused_count == 0 && is_right == 1, "a member stands between a number and an object");
}

/**
 * Pushes an object of json_decode() with two members, and a member after it.
 *
 * @return int
 *   The number of failures.
 */
static int check_decoded_object(void) {
  struct json *array = json_array();
  struct json *decoded = json_decode("{\"a\":1,\"b\":2}");
  struct json *member = json_object_number("c", 3);
  int refused_count = json_push(array, decoded);
  refused_count += json_push(array, member);
  const int is_right = is_array(array, "[{\"a\":1,\"b\":2},{\"c\":3}]");
  json_destroy(array);
  return report(refused_count == 0 && is_right == 1, "an object with two members stays one element");
}

/**
 * Goes on with a member after it was pushed.
 *
 * @return int
 *   The number of failures.
 */
static int check_kept_address(void) {
  struct json *array = json_array();
  struct json *person = json_object("person", NULL);
  struct json *name = json_object_string("name", "Ana");
  struct json *age = json_object_number("age", 30);
  int refused_count = json_push(array, person);
  refused_count += json_push(person, name);
  refused_count += json_push(person, age);
  const int is_right = is_array(array, "[{\"person\":{\"name\":\"Ana\",\"age\":30}}]");
  json_destroy(array);
  return report(refused_count == 0 && is_right == 1, "more goes into a member after it was pushed");
}

/**
 * Pushes members into an object, which needs no object around them.
 *
 * @return int
 *   The number of failures.
 */
static int check_members_of_object(void) {
  struct json *object = json_empty_object();
  struct json *first = json_object_number("x", 1);
  struct json *second = json_object_number("y", 2);
  int refused_count = json_push(object, first);
  refused_count += json_push(object, second);
  const int is_right = is_array(object, "{\"x\":1,\"y\":2}");
  const int is_same_node = (object != NULL && object->value == first);
  json_destroy(object);
  return report(refused_count == 0 && is_right == 1 && is_same_node == 1, "the members of an object stay as they are");
}

/**
 * Pushes three items at once, and then a list with a hole.
 *
 * @return int
 *   The number of failures.
 */
static int check_lists(void) {
  struct json *array = json_array();
  struct json *items[] = {json_object_number("x", 1), json_number(2), json_object_number("y", 3)};
  int status = json_push_multiple(array, items, 3);
  int is_right = is_array(array, "[{\"x\":1},2,{\"y\":3}]");
  int failures = report(status == 0 && is_right == 1, "json_push_multiple() adds members and values in their order");

  // Two good items stand before the missing one. All of them stay the caller's.
  struct json *refused_items[] = {json_object_number("z", 4), json_number(5), NULL};
  status = json_push_multiple(array, refused_items, 3);
  is_right = is_array(array, "[{\"x\":1},2,{\"y\":3}]");
  failures += report(status == 1 && is_right == 1, "json_push_multiple() with a missing item changes nothing");
  const int is_free = (refused_items[1] != NULL && refused_items[1]->prev == NULL && refused_items[1]->next == NULL);
  failures += report(is_free, "a refused item is linked to nothing");
  json_destroy_multiple(refused_items, 3);

  // A number holds no children.
  struct json *number = json_number(1);
  struct json *other_items[] = {json_object_number("z", 4)};
  status = json_push_multiple(number, other_items, 1);
  failures += report(status == 1, "json_push_multiple() refuses a container that holds no children");
  json_destroy_multiple(other_items, 1);
  json_destroy(number);
  status = json_push_multiple(array, NULL, 1);
  failures += report(status == 1, "json_push_multiple() refuses a missing list");
  json_destroy(array);
  return failures;
}

/**
 * Checks that each node of a chain leads back to the one before it.
 *
 * @param const struct json *first
 *   The first node.
 * @param size_t expected_count
 *   The number of nodes.
 *
 * @return int
 *   1 when the chain is right, otherwise 0.
 */
static int is_chain(const struct json *first, size_t expected_count) {
  const struct json *previous = NULL;
  size_t count = 0;
  for (const struct json *node = first; node != NULL; node = node->next) {
    if (node->prev != previous) {
      return 0;
    }
    previous = node;
    count++;
  }
  return (count == expected_count) ? 1 : 0;
}

/**
 * Checks the links of the nodes that json_decode() makes.
 *
 * @return int
 *   The number of failures.
 */
static int check_decoded_links(void) {
  struct json *array = json_decode("[1,{\"a\":2},3]");
  int is_right = (array != NULL && is_chain(array->value, 3) == 1);
  int failures = report(is_right, "the elements of a decoded array lead to each other");
  json_destroy(array);
  struct json *object = json_decode("{\"a\":1,\"b\":2,\"c\":3}");
  is_right = is_chain(object, 3);
  failures += report(is_right, "the members of a decoded object lead to each other");
  json_destroy(object);
  return failures;
}

/** {@inheritdoc} */
int run_json_array_member_unit_tests(void) {
  int failures = check_two_members();
  failures += check_member_and_values();
  failures += check_decoded_object();
  failures += check_kept_address();
  failures += check_members_of_object();
  failures += check_lists();
  failures += check_decoded_links();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
