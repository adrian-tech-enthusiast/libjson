#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/json.h"
#include "json_iterator_unit_tests.h"

/**
 * Room for the name of a check: its text, and a JSON text or two.
 */
#define NAME_SIZE 512

/**
 * Checks a node that was found and has to be a string.
 *
 * @param const char *search
 *   What was searched.
 * @param const struct json *node
 *   The node, or NULL when there is none.
 * @param const char *expected_value
 *   The string.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_found_string(const char *search, const struct json *node, const char *expected_value) {
  const char *value = NULL;
  if (node != NULL && node->type == JSON_STRING) {
    value = (const char *)node->value;
  }
  const int is_right = (value != NULL && strcmp(value, expected_value) == 0);
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "it is the string '%s' ('%s')", expected_value, (value != NULL) ? value : "NULL");
  return unit_test_report(search, is_right, name);
}

/**
 * Checks a node that was found and has to be a number.
 *
 * @param const char *search
 *   What was searched.
 * @param const struct json *node
 *   The node, or NULL when there is none.
 * @param const double expected_value
 *   The number.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_found_number(const char *search, const struct json *node, const double expected_value) {
  if (node == NULL || node->type != JSON_NUMBER || node->value == NULL) {
    return unit_test_report(search, 0, "it is a number");
  }
  return unit_test_value(search, *(const double *)node->value, expected_value, 0.0);
}

/**
 * Checks the string that json_find_node() finds at a path.
 *
 * @param struct json *object
 *   The object to search.
 * @param const char *path
 *   The path, with '.' between its keys.
 * @param const char *expected_value
 *   The string.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_string_at_path(struct json *object, const char *path, const char *expected_value) {
  char search[NAME_SIZE];
  snprintf(search, sizeof(search), "json_find_node(): %s", path);
  const struct json *node = json_find_node(object, path, '.');
  return check_found_string(search, node, expected_value);
}

/**
 * Checks the number that json_find_node() finds at a path.
 *
 * @param struct json *object
 *   The object to search.
 * @param const char *path
 *   The path, with '.' between its keys.
 * @param const double expected_value
 *   The number.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_number_at_path(struct json *object, const char *path, const double expected_value) {
  char search[NAME_SIZE];
  snprintf(search, sizeof(search), "json_find_node(): %s", path);
  const struct json *node = json_find_node(object, path, '.');
  return check_found_number(search, node, expected_value);
}

/**
 * Check that a json_find_node lookup finds no node and returns NULL.
 *
 * This function runs the lookup of the given path and checks that it returns
 * NULL. A NULL object, a NULL path, a path that reaches an array or an empty
 * object, and a path whose segment is not one of the keys must all return NULL.
 *
 * @param struct json *object
 *   The JSON object to search, which may be NULL.
 * @param const char *path
 *   The path to search for, which may be NULL.
 * @param const char *description
 *   What the lookup is, for the name of the check; the path itself may be NULL,
 *   so it is not printed.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_not_found_at_path(struct json *object, const char *path, const char *description) {
  const struct json *node = json_find_node(object, path, '.');
  return unit_test_report("json_find_node()", node == NULL, description);
}

/**
 * Checks the number that json_find_node_by_index() finds in an array.
 *
 * @param struct json *array
 *   The array to search.
 * @param const int index
 *   The index of the element, from 0.
 * @param const double expected_value
 *   The number.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_element_at_index(struct json *array, const int index, const double expected_value) {
  char search[NAME_SIZE];
  snprintf(search, sizeof(search), "json_find_node_by_index(): the element %d", index);
  const struct json *node = json_find_node_by_index(array, index);
  return check_found_number(search, node, expected_value);
}

/**
 * Check that a json_find_node_by_index lookup finds no element and returns NULL.
 *
 * This function runs the lookup of the given index and checks that it returns
 * NULL. An index past the last element, a negative index, and index 0 of an
 * empty array must all return NULL.
 *
 * @param struct json *object
 *   The JSON array to search.
 * @param const int index
 *   The index to search for.
 * @param const char *description
 *   What the lookup is, for the name of the check.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_not_found_at_index(struct json *object, const int index, const char *description) {
  const struct json *node = json_find_node_by_index(object, index);
  return unit_test_report("json_find_node_by_index()", node == NULL, description);
}

/**
 * Check that the built document finds its nodes.
 *
 * The built document is {"employee": <the built employee object>}; the check
 * finds the "name", "age" and "city" nodes through the "employee" path, with
 * their values. The caller owns the document and destroys it.
 *
 * @param struct json *built
 *   The built document, one node without a key whose value is the chain of
 *   its members.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_built_document_finds_its_nodes(struct json *built) {
  int failures = check_string_at_path(built, "employee.name", "John");
  failures += check_number_at_path(built, "employee.age", 30.0);
  failures += check_string_at_path(built, "employee.city", "New York");
  return failures;
}

/**
 * Check that the built employee object finds its own members.
 *
 * The built employee object is one node without a key whose value is the
 * chain of its members; the check finds the "name", "age" and "city" members
 * in it, with their values: the issue's reproduction, where the lookup
 * returned NULL. The caller owns the object and destroys it.
 *
 * @param struct json *employee
 *   The built employee object to search.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_employee_object_finds_its_members(struct json *employee) {
  int failures = check_string_at_path(employee, "name", "John");
  failures += check_number_at_path(employee, "age", 30.0);
  failures += check_string_at_path(employee, "city", "New York");
  return failures;
}

/**
 * Check that the decoded document finds the same nodes.
 *
 * The check finds the "name", "age" and "city" nodes through the "employee"
 * path of the decoded document, with their values. The caller owns the
 * document and destroys it.
 *
 * @param struct json *decoded
 *   The decoded document to search.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_decoded_document_finds_its_nodes(struct json *decoded) {
  int failures = check_string_at_path(decoded, "employee.name", "John");
  failures += check_number_at_path(decoded, "employee.age", 30.0);
  failures += check_string_at_path(decoded, "employee.city", "New York");
  return failures;
}

/**
 * Check that a built object and its decoded version find the same nodes.
 *
 * This function builds the document {"employee":{"name":"John","age":30,
 * "city":"New York"}} with json_empty_object() and json_push, so every object
 * is one node without a key whose value is the chain of its members, and
 * decodes the same document from text. Both must find the same nodes for
 * every path: the paths through the built document, the paths into the built
 * employee object itself (the issue's reproduction), and the same paths in
 * the decoded document.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_built_and_decoded_find_same_nodes(void) {
  // Build the employee object used by the encode tests:
  // {
  //   "name": "John",
  //   "age": 30,
  //   "city": "New York"
  // }
  // Every object is one node without a key (json_empty_object), and json_push
  // builds its members as the chain in the node's value.
  struct json *employee = json_empty_object();
  struct json *name_member = json_object_string("name", "John");
  int refused_count = json_push(employee, name_member);
  struct json *age_member = json_object_number("age", 30);
  refused_count += json_push(employee, age_member);
  struct json *city_member = json_object_string("city", "New York");
  refused_count += json_push(employee, city_member);
  // Build the document: {"employee": <the built employee object>}. The built
  // document owns the employee object, its member's value, so destroying it
  // destroys the employee object too.
  struct json *built = json_empty_object();
  struct json *employee_member = json_object("employee", employee);
  refused_count += json_push(built, employee_member);
  int failures = unit_test_report("json_push()", refused_count == 0, "the document is built");

  // Decode the same document from text.
  struct json *decoded = json_decode("{\"employee\":{\"name\":\"John\",\"age\":30,\"city\":\"New York\"}}");

  // The built document finds the nodes of the decoded one: the same type and
  // the same value at each path through "employee".
  failures += check_built_document_finds_its_nodes(built);

  // The built employee object, one node without a key, finds its own members:
  // the issue's reproduction, where the lookup returned NULL.
  failures += check_employee_object_finds_its_members(employee);

  // The decoded document finds the same nodes for the same paths.
  failures += check_decoded_document_finds_its_nodes(decoded);

  // Clean up allocated memory.
  json_destroy(decoded);
  json_destroy(built);
  return failures;
}

/**
 * Check that the members of an array's object element are found.
 *
 * The decoder keeps each object element of an array in one node without a
 * key (#37), the form json_empty_object() and json_push build. This function
 * decodes an array of two objects, takes each element with
 * json_find_node_by_index, and finds the member of each: "a" in the first
 * element and "b" in the second; the member of the other element is not found
 * in it.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_object_element_members_are_found(void) {
  // Decode an array of two objects: the first holds "a", the second "b".
  struct json *decoded_array = json_decode("[{\"a\":\"x\"},{\"b\":2}]");
  // The first element, the node without a key whose value is the chain of
  // its members: the search must find "a" in it.
  struct json *first_element = json_find_node_by_index(decoded_array, 0);
  int failures = check_string_at_path(first_element, "a", "x");
  // "b" is the second element's member: the search must not find it in the
  // first element.
  failures += check_not_found_at_path(first_element, "b", "'b' is not in the first element");
  // The second element finds its own member, with its value.
  struct json *second_element = json_find_node_by_index(decoded_array, 1);
  failures += check_number_at_path(second_element, "b", 2.0);
  json_destroy(decoded_array);
  return failures;
}

/**
 * Check that json_find_node_by_index finds an object member by the index's
 * digits.
 *
 * JSON requires every key to be a string, so on any node that is not an
 * array the index is turned into a string and looked up as a key. The check
 * decodes an object whose keys are "0" and "1", finds each member by its
 * index with its value, and requires nothing for an index that is not a
 * key, or for the negative index -1.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_object_member_by_index(void) {
  // Decode the object whose keys are the digits 0 and 1.
  struct json *decoded = json_decode("{\"0\":\"x\",\"1\":2}");
  // The member at index 0 is the string "x", and the one at index 1 the number 2.
  const struct json *first_member = json_find_node_by_index(decoded, 0);
  int failures = check_found_string("json_find_node_by_index(): the member \"0\"", first_member, "x");
  const struct json *second_member = json_find_node_by_index(decoded, 1);
  failures += check_found_number("json_find_node_by_index(): the member \"1\"", second_member, 2.0);
  // An index that is not a key finds nothing, and neither does a negative one.
  failures += check_not_found_at_index(decoded, 2, "the index 2 is not a key");
  failures += check_not_found_at_index(decoded, -1, "the index -1 is not a key");
  json_destroy(decoded);
  return failures;
}

/**
 * Check that json_get_array finds the array member and nothing else.
 *
 * The check calls json_get_array on the object with one member of each
 * type: it must find the array member "arr", and it must return NULL for
 * the number member "n", for the missing path "missing", and for the NULL
 * object. The caller owns the decoded object and frees it.
 *
 * @param struct json *decoded
 *   The decoded object with one member of each type.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_json_get_array(struct json *decoded) {
  // The array member is found with its type.
  const struct json *array = json_get_array(decoded, "arr");
  int failures = unit_test_report("json_get_array()", array != NULL && array->type == JSON_ARRAY, "it finds the array");
  // Nothing comes for a member of another type, a missing path and no object.
  const struct json *number = json_get_array(decoded, "n");
  failures += unit_test_report("json_get_array()", number == NULL, "a number gives NULL");
  const struct json *missing = json_get_array(decoded, "missing");
  failures += unit_test_report("json_get_array()", missing == NULL, "a missing path gives NULL");
  const struct json *nothing = json_get_array(NULL, "arr");
  failures += unit_test_report("json_get_array()", nothing == NULL, "no object gives NULL");
  return failures;
}

/**
 * Check that json_get_object finds the object member and nothing else.
 *
 * The check calls json_get_object on the object with one member of each
 * type: it must find the object member "o", and it must return NULL for
 * the string member "s" and for the missing path "missing". The caller
 * owns the decoded object and frees it.
 *
 * @param struct json *decoded
 *   The decoded object with one member of each type.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_json_get_object(struct json *decoded) {
  // The object member is found with its type.
  const struct json *object = json_get_object(decoded, "o");
  int failures = unit_test_report("json_get_object()", object != NULL && object->type == JSON_OBJECT, "it finds the object");
  // Nothing comes for a member of another type and a missing path.
  const struct json *string = json_get_object(decoded, "s");
  failures += unit_test_report("json_get_object()", string == NULL, "a string gives NULL");
  const struct json *missing = json_get_object(decoded, "missing");
  failures += unit_test_report("json_get_object()", missing == NULL, "a missing path gives NULL");
  return failures;
}

/**
 * Check that json_get_number finds the number member's value only.
 *
 * The check calls json_get_number on the object with one member of each
 * type: it must find the number member "n" and read its value, and it must
 * return NULL for the string member "s", for the missing path "missing",
 * and for the NULL object. The caller owns the decoded object and frees it.
 *
 * @param struct json *decoded
 *   The decoded object with one member of each type.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_json_get_number(struct json *decoded) {
  // The number member's value is found.
  const double *number = json_get_number(decoded, "n");
  const int is_right = (number != NULL && *number == 5.0);
  int failures = unit_test_report("json_get_number()", is_right, "it finds the number 5");
  // Nothing comes for a member of another type, a missing path and no object.
  const void *string = json_get_number(decoded, "s");
  failures += unit_test_report("json_get_number()", string == NULL, "a string gives NULL");
  const void *missing = json_get_number(decoded, "missing");
  failures += unit_test_report("json_get_number()", missing == NULL, "a missing path gives NULL");
  const void *nothing = json_get_number(NULL, "n");
  failures += unit_test_report("json_get_number()", nothing == NULL, "no object gives NULL");
  return failures;
}

/**
 * Check that json_get_number_string finds the string member's value only.
 *
 * The check calls json_get_number_string on the object with one member of
 * each type: it must find the string member "s" and read its text, and it
 * must return NULL for the number member "n", for the missing path
 * "missing", and for the NULL object. The caller owns the decoded object
 * and frees it.
 *
 * @param struct json *decoded
 *   The decoded object with one member of each type.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_json_get_number_string(struct json *decoded) {
  // The string member's value is found.
  const char *text = json_get_number_string(decoded, "s");
  const int is_right = (text != NULL && strcmp(text, "text") == 0);
  int failures = unit_test_report("json_get_number_string()", is_right, "it finds the string 'text'");
  // Nothing comes for a member of another type, a missing path and no object.
  const void *number = json_get_number_string(decoded, "n");
  failures += unit_test_report("json_get_number_string()", number == NULL, "a number gives NULL");
  const void *missing = json_get_number_string(decoded, "missing");
  failures += unit_test_report("json_get_number_string()", missing == NULL, "a missing path gives NULL");
  const void *nothing = json_get_number_string(NULL, "s");
  failures += unit_test_report("json_get_number_string()", nothing == NULL, "no object gives NULL");
  return failures;
}

/**
 * Check that the retrieval functions find only the node type they document.
 *
 * json_get_array, json_get_object, json_get_number and
 * json_get_number_string each find the node at the path and return it only
 * when the node holds the type the function documents; every other case
 * returns NULL. The check decodes an object holding a string, a number, an
 * object and an array member, and hands it to the check of each retrieval
 * function, which checks it on its own member, on a member of another type,
 * on a missing path, and on a NULL object.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_retrieval_functions(void) {
  // Decode the object with one member of each type:
  // {"s":"text","n":5,"o":{"a":1},"arr":[1,2]}.
  struct json *decoded = json_decode("{\"s\":\"text\",\"n\":5,\"o\":{\"a\":1},\"arr\":[1,2]}");
  // Each function finds only the member of its own type.
  int failures = check_json_get_array(decoded);
  failures += check_json_get_object(decoded);
  failures += check_json_get_number(decoded);
  failures += check_json_get_number_string(decoded);
  json_destroy(decoded);
  return failures;
}

/**
 * Build the employee object the lookup checks search: a key node "employee"
 * whose children are the "name", "age" and "city" key nodes.
 *
 * {
 *   "employee": {
 *     "name": "John",
 *     "age": 30,
 *     "city": "New York"
 *   }
 * }
 *
 * The "employee" node holds its children in its value chain, and a decoded
 * object starts at its first key node, so each lookup path starts with the
 * "employee" key and has one more segment. The caller owns the object and
 * destroys it.
 *
 * @return struct json*
 *   The "employee" key node, or NULL on failure.
 */
static struct json *build_employee_object(void) {
  struct json *employee = json_object("employee", NULL);
  if (employee == NULL) {
    return NULL;
  }
  // Add properties to the employee object.
  struct json *name_member = json_object_string("name", "John");
  int refused_count = json_push(employee, name_member);
  struct json *age_member = json_object_number("age", 30);
  refused_count += json_push(employee, age_member);
  struct json *city_member = json_object_string("city", "New York");
  refused_count += json_push(employee, city_member);
  if (refused_count != 0) {
    json_destroy(employee);
    return NULL;
  }
  // The employee object is built.
  return employee;
}

/**
 * Check the lookups on the built employee node.
 *
 * The check finds the node at each of the two-segment paths "employee.name",
 * "employee.age" and "employee.city", with their values, and requires NULL
 * for a NULL object and for a NULL path instead of crashing. The caller owns
 * the employee object and destroys it.
 *
 * @param struct json *employee
 *   The built "employee" node to search.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_employee_node_lookups(struct json *employee) {
  // Find the node at each path; the paths have two segments, and
  // json_find_node must split them on '.' only.
  int failures = check_string_at_path(employee, "employee.name", "John");
  failures += check_number_at_path(employee, "employee.age", 30.0);
  failures += check_string_at_path(employee, "employee.city", "New York");
  // A NULL object and a NULL path return NULL instead of crashing.
  failures += check_not_found_at_path(NULL, "a", "no object gives NULL");
  failures += check_not_found_at_path(employee, NULL, "no path gives NULL");
  return failures;
}

/**
 * Check the lookups that find no node: the empty object and the array.
 *
 * An empty object has no members, so no path finds a node in it; and a path
 * segment cannot reach an array's element, so the lookup of "items.0"
 * through an array returns NULL. The check owns the nodes it builds and
 * destroys them.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_lookups_that_find_nothing(void) {
  // An empty object has no members, so no path finds a node in it.
  struct json *empty_object = json_empty_object();
  int failures = check_not_found_at_path(empty_object, "a", "an empty object has no 'a'");
  json_destroy(empty_object);

  // A decoded object whose "items" key holds an array: a path segment cannot
  // reach an array's element, so the lookup returns NULL instead of reading a
  // node without a key.
  struct json *decoded = json_decode("{\"items\":[10]}");
  failures += check_not_found_at_path(decoded, "items.0", "'items.0' reaches no element of an array");
  json_destroy(decoded);
  return failures;
}

/**
 * Check the lookups of an array's elements by their index.
 *
 * The check decodes an object whose "items" key holds [10,20], takes the
 * array with json_get_array, finds its elements 0 and 1 with their values,
 * and requires NULL for the index 2, past the last element, and for the
 * negative index -1. The check owns the decoded object and destroys it.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_array_element_lookups(void) {
  // An array's element, reached by its index instead of a path: decode an
  // object whose "items" key holds [10,20], take the array with
  // json_get_array, and find its elements 0 and 1, with their values.
  struct json *decoded_with_array = json_decode("{\"items\":[10,20]}");
  struct json *items = json_get_array(decoded_with_array, "items");
  int failures = check_element_at_index(items, 0, 10.0);
  failures += check_element_at_index(items, 1, 20.0);
  // An index past the last element finds nothing, and neither does a negative one.
  failures += check_not_found_at_index(items, 2, "the index 2 is past the last element");
  failures += check_not_found_at_index(items, -1, "the index -1 is before the first element");
  json_destroy(decoded_with_array);
  return failures;
}

/**
 * Check that index 0 of an empty array finds nothing.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_empty_array_index_lookup(void) {
  struct json *empty_array = json_array();
  const int failures = check_not_found_at_index(empty_array, 0, "an empty array has no element 0");
  json_destroy(empty_array);
  return failures;
}

/**
 * Check the rules of the path segments: the empty segment and the key prefix.
 *
 * Empty segments are skipped, so "employee..name" finds the same node as
 * "employee.name"; a segment that is a prefix of a key finds nothing, because
 * the key must have the segment's length and characters. The caller owns the
 * employee object and destroys it.
 *
 * @param struct json *employee
 *   The built "employee" node to search.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_path_segment_rules(struct json *employee) {
  // Empty segments are skipped, so "employee..name" finds the same node as
  // "employee.name".
  int failures = check_string_at_path(employee, "employee..name", "John");
  // A segment that is a prefix of a key finds nothing: the key must have the
  // segment's length and characters.
  failures += check_not_found_at_path(employee, "employee.nam", "the beginning of a key finds nothing");
  return failures;
}

/** {@inheritdoc} */
int run_json_iterator_unit_tests(void) {
  // Build the employee object the lookups search: a key node "employee"
  // whose children are the "name", "age" and "city" key nodes.
  struct json *employee = build_employee_object();
  // The two-segment paths, the NULL object and the NULL path.
  int failures = check_employee_node_lookups(employee);
  // The lookups that find no node: the empty object and the array.
  failures += check_lookups_that_find_nothing();
  // The array's elements, reached by their index instead of a path.
  failures += check_array_element_lookups();
  // Index 0 of an empty array finds nothing.
  failures += check_empty_array_index_lookup();
  // The path segment rules: the empty segment and the key prefix.
  failures += check_path_segment_rules(employee);
  json_destroy(employee);

  // A built object, one node without a key whose value is the chain of its
  // members, and its decoded version find the same nodes for every path, and
  // the members of a decoded array's object elements are found (#38).
  failures += check_built_and_decoded_find_same_nodes();
  failures += check_object_element_members_are_found();
  // An object member is found by its index's digits, as the lookup's doc
  // says: on any node that is not an array, the index is a key (#16).
  failures += check_object_member_by_index();
  // The retrieval functions find only the node type they document (#16).
  failures += check_retrieval_functions();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
