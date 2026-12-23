#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <test.h>
#include "../include/json.h"
#include "json_missing_unit_tests.h"

/**
 * Checks the calls without a text, a node or a list of nodes.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_missing_arguments(void) {
  int failure_count = 0;
  struct json *decoded = json_decode(NULL);
  failure_count += unit_test_report("json_decode()", decoded == NULL, "it gives NULL without a text");
  json_destroy(decoded);
  char *encoded = json_encode(NULL);
  failure_count += unit_test_report("json_encode()", encoded == NULL, "it gives NULL without a node");
  allocator_free(encoded);
  const struct json *found = json_find_node(NULL, "name", '.');
  failure_count += unit_test_report("json_find_node()", found == NULL, "it gives NULL without a node");
  found = json_find_node_by_index(NULL, 0);
  failure_count += unit_test_report("json_find_node_by_index()", found == NULL, "it gives NULL without a node");
  struct json *no_items[] = {NULL};
  const int status = json_push_multiple(NULL, no_items, 0);
  failure_count += unit_test_report("json_push_multiple()", status == 1, "it refuses a missing container, also without children");
  // The memory checks that run the tests see a read through the missing list.
  json_destroy_multiple(NULL, 1);
  failure_count += unit_test_report("json_destroy_multiple()", 1, "it leaves a missing list alone");
  return failure_count;
}

/**
 * Checks that no node is at each of the given paths.
 *
 * @param const char *document
 *   The document to search.
 * @param const char *const *paths
 *   The paths.
 * @param size_t path_count
 *   Their number.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_nothing_at_paths(const char *document, const char *const *paths, size_t path_count) {
  struct json *decoded = json_decode(document);
  if (decoded == NULL) {
    return unit_test_report("json_decode()", 0, "the document can be read");
  }
  int failure_count = 0;
  for (size_t i = 0; i < path_count; ++i) {
    const struct json *found = json_find_node(decoded, paths[i], '.');
    printf("The path '%s' in %s. ", paths[i], document);
    failure_count += unit_test_report("json_find_node()", found == NULL, "it finds nothing there");
  }
  json_destroy(decoded);
  return failure_count;
}

/**
 * Checks paths without a name, and paths that go on below a value that has no
 * members.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_paths_to_nothing(void) {
  const char *const empty_paths[] = {"", ".", "..."};
  const char *const too_long_paths[] = {"text.k", "number.k", "bool.k", "nothing.k", "list.k", "object.k.k"};
  int failure_count = check_nothing_at_paths("{\"a\":1}", empty_paths, 3);
  failure_count += check_nothing_at_paths("{\"text\":\"two words\",\"number\":1,\"bool\":true,\"nothing\":null,\"list\":[{\"k\":1}],\"object\":{\"k\":\"v\"}}", too_long_paths, 6);
  return failure_count;
}

/**
 * Checks an array, and a node of every other kind, at indexes that it doesn't
 * have.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_indexes_past_the_end(void) {
  const char *documents[] = {"[1,2]", "[]", "{\"0\":1}", "{}"};
  const int indexes[] = {2, 3, 100};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(documents) / sizeof(documents[0]); ++i) {
    struct json *decoded = json_decode(documents[i]);
    if (decoded == NULL) {
      failure_count += unit_test_report("json_decode()", 0, "the document can be read");
      continue;
    }
    for (size_t j = 0; j < sizeof(indexes) / sizeof(indexes[0]); ++j) {
      const struct json *found = json_find_node_by_index(decoded, indexes[j]);
      printf("Index %d of %s. ", indexes[j], documents[i]);
      failure_count += unit_test_report("json_find_node_by_index()", found == NULL, "it finds nothing there");
    }
    json_destroy(decoded);
  }
  return failure_count;
}

/**
 * Checks what the library does with the member "a" of an object when the member
 * has no node as its value.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_member_without_a_node(void) {
  struct json *member = json_object("a", NULL);
  if (member == NULL) {
    return unit_test_report("the tree for this test", 0, "the member could be made");
  }
  const struct json *found = json_find_node(member, "a", '.');
  int failure_count = unit_test_report("json_find_node()", found == NULL, "it finds no value in a member without one");
  found = json_find_node(member, "a.b", '.');
  failure_count += unit_test_report("json_find_node()", found == NULL, "it finds nothing below a member without a value");
  char *encoded = json_encode(member);
  failure_count += unit_test_report("json_encode()", encoded == NULL, "it refuses a member without a value");
  allocator_free(encoded);
  json_destroy(member);
  return failure_count;
}

/**
 * Checks what a getter gives for a node of its own type that holds nothing.
 *
 * @param enum json_type type
 *   The type of the node: an array, an object, a number or a string.
 * @param const char *getter
 *   The getter's name.
 * @param const char *description
 *   What is checked.
 *
 * @return int
 *   0 when the getter gives NULL, otherwise 1.
 */
static int check_getter_without_a_value(enum json_type type, const char *getter, const char *description) {
  struct json *empty_node = json_create(type, NULL);
  struct json *member = json_object("a", empty_node);
  if (empty_node == NULL || member == NULL) {
    json_destroy(empty_node);
    json_destroy(member);
    return unit_test_report("the tree for this test", 0, "the member could be made");
  }
  const void *result = NULL;
  if (type == JSON_ARRAY) {
    result = json_get_array(member, "a");
  } else if (type == JSON_OBJECT) {
    result = json_get_object(member, "a");
  } else if (type == JSON_NUMBER) {
    result = json_get_number(member, "a");
  } else {
    result = json_get_number_string(member, "a");
  }
  json_destroy(member);
  return unit_test_report(getter, result == NULL, description);
}

/**
 * Checks the four getters with nodes that hold nothing.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_getters_without_a_value(void) {
  int failure_count = check_getter_without_a_value(JSON_ARRAY, "json_get_array()", "it gives NULL for an empty array");
  failure_count += check_getter_without_a_value(JSON_OBJECT, "json_get_object()", "it gives NULL for an empty object");
  failure_count += check_getter_without_a_value(JSON_NUMBER, "json_get_number()", "it gives NULL for a number without a value");
  failure_count += check_getter_without_a_value(JSON_STRING, "json_get_number_string()", "it gives NULL for a string without a value");
  return failure_count;
}

/**
 * Checks that a node of a type that the library doesn't know is refused.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_unknown_type(void) {
  struct json *node = json_null();
  if (node == NULL) {
    return unit_test_report("the tree for this test", 0, "the node could be made");
  }
  // The types count from JSON_STRING to JSON_NULL.
  node->type = (enum json_type)(JSON_NULL + 1);
  char *encoded = json_encode(node);
  allocator_free(encoded);
  json_destroy(node);
  return unit_test_report("json_encode()", encoded == NULL, "it refuses a node of an unknown type");
}

/** {@inheritdoc} */
int run_json_missing_unit_tests(void) {
  // Every check runs, also after one that failed.
  int failure_count = check_missing_arguments();
  failure_count += check_paths_to_nothing();
  failure_count += check_indexes_past_the_end();
  failure_count += check_member_without_a_node();
  failure_count += check_getters_without_a_value();
  failure_count += check_unknown_type();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
