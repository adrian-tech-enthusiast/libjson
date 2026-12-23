#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/json.h"
#include "json_iterator_unit_tests.h"

/**
 * Check the node json_find_node returns for a path whose node holds a string value.
 *
 * This function finds the node at the given path and checks that it is a
 * JSON string holding the expected value.
 *
 * @param struct json *object
 *   The JSON object to search.
 * @param const char *path
 *   The path to the desired JSON node, using '.' as a separator for nested nodes.
 * @param const char *expected_value
 *   The expected string value of the node at the path.
 *
 * @return int
 *   EXIT_SUCCESS if the node is found and holds the expected value, otherwise EXIT_FAILURE.
 */
static int check_string_at_path(struct json *object, const char *path, const char *expected_value) {
  // Find the node at the path.
  struct json *node = json_find_node(object, path, '.');
  if (node == NULL) {
    fprintf(stderr, "Failed to find '%s' in the JSON object.\n", path);
    return EXIT_FAILURE;
  }
  // Check that the node is a JSON string.
  if (node->type != JSON_STRING || node->value == NULL) {
    fprintf(stderr, "The node at '%s' is not a JSON string.\n", path);
    return EXIT_FAILURE;
  }
  // Check the string value.
  const char *value = (const char *)node->value;
  if (strcmp(value, expected_value) != 0) {
    fprintf(stderr, "The value '%s' at '%s' does not match expected value '%s'.\n", value, path, expected_value);
    return EXIT_FAILURE;
  }
  printf("Found node at '%s': '%s'.\n", path, value);
  return EXIT_SUCCESS;
}

/**
 * Check the node json_find_node returns for a path whose node holds a number value.
 *
 * This function finds the node at the given path and checks that it is a
 * JSON number holding the expected value.
 *
 * @param struct json *object
 *   The JSON object to search.
 * @param const char *path
 *   The path to the desired JSON node, using '.' as a separator for nested nodes.
 * @param double expected_value
 *   The expected number value of the node at the path.
 *
 * @return int
 *   EXIT_SUCCESS if the node is found and holds the expected value, otherwise EXIT_FAILURE.
 */
static int check_number_at_path(struct json *object, const char *path, double expected_value) {
  // Find the node at the path.
  struct json *node = json_find_node(object, path, '.');
  if (node == NULL) {
    fprintf(stderr, "Failed to find '%s' in the JSON object.\n", path);
    return EXIT_FAILURE;
  }
  // Check that the node is a JSON number.
  if (node->type != JSON_NUMBER || node->value == NULL) {
    fprintf(stderr, "The node at '%s' is not a JSON number.\n", path);
    return EXIT_FAILURE;
  }
  // Check the number value.
  double value = *(double *)node->value;
  if (value != expected_value) {
    fprintf(stderr, "The value '%lf' at '%s' does not match expected value '%lf'.\n", value, path, expected_value);
    return EXIT_FAILURE;
  }
  printf("Found node at '%s': %lf.\n", path, value);
  return EXIT_SUCCESS;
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
 *   What the lookup is, for the error message; the path itself may be NULL, so
 *   it is not printed.
 *
 * @return int
 *   EXIT_SUCCESS if the lookup returns NULL, otherwise EXIT_FAILURE.
 */
static int check_not_found_at_path(struct json *object, const char *path, const char *description) {
  // Run the lookup; it must return NULL.
  struct json *node = json_find_node(object, path, '.');
  if (node != NULL) {
    fprintf(stderr, "%s did not return NULL.\n", description);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

/**
 * Check the element json_find_node_by_index returns for an array's index.
 *
 * This function finds the element at the given index and checks that it is
 * a JSON number holding the expected value.
 *
 * @param struct json *array
 *   The JSON array to search.
 * @param const int index
 *   The index of the desired element, counting from 0.
 * @param double expected_value
 *   The expected number value of the element at the index.
 *
 * @return int
 *   EXIT_SUCCESS if the element is found and holds the expected value, otherwise EXIT_FAILURE.
 */
static int check_element_at_index(struct json *array, const int index, double expected_value) {
  // Find the element at the index.
  struct json *node = json_find_node_by_index(array, index);
  if (node == NULL) {
    fprintf(stderr, "Failed to find the element at index %d in the JSON array.\n", index);
    return EXIT_FAILURE;
  }
  // Check that the element is a JSON number.
  if (node->type != JSON_NUMBER || node->value == NULL) {
    fprintf(stderr, "The element at index %d is not a JSON number.\n", index);
    return EXIT_FAILURE;
  }
  // Check the number value.
  double value = *(double *)node->value;
  if (value != expected_value) {
    fprintf(stderr, "The value '%lf' at index %d does not match expected value '%lf'.\n", value, index, expected_value);
    return EXIT_FAILURE;
  }
  printf("Found element at index %d: %lf.\n", index, value);
  return EXIT_SUCCESS;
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
 *   What the lookup is, for the error message.
 *
 * @return int
 *   EXIT_SUCCESS if the lookup returns NULL, otherwise EXIT_FAILURE.
 */
static int check_not_found_at_index(struct json *object, const int index, const char *description) {
  // Run the lookup; it must return NULL.
  struct json *node = json_find_node_by_index(object, index);
  if (node != NULL) {
    fprintf(stderr, "%s did not return NULL.\n", description);
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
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
 *   EXIT_SUCCESS if the document finds every node, otherwise EXIT_FAILURE.
 */
static int check_built_document_finds_its_nodes(struct json *built) {
  if (check_string_at_path(built, "employee.name", "John") == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_number_at_path(built, "employee.age", 30.0) == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_string_at_path(built, "employee.city", "New York") == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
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
 *   EXIT_SUCCESS if the object finds every member, otherwise EXIT_FAILURE.
 */
static int check_employee_object_finds_its_members(struct json *employee) {
  if (check_string_at_path(employee, "name", "John") == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_number_at_path(employee, "age", 30.0) == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_string_at_path(employee, "city", "New York") == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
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
 *   EXIT_SUCCESS if the document finds every node, otherwise EXIT_FAILURE.
 */
static int check_decoded_document_finds_its_nodes(struct json *decoded) {
  if (check_string_at_path(decoded, "employee.name", "John") == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_number_at_path(decoded, "employee.age", 30.0) == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_string_at_path(decoded, "employee.city", "New York") == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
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
 *   EXIT_SUCCESS if both find the same nodes for every path,
 *   otherwise EXIT_FAILURE.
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
  if (employee == NULL) {
    fprintf(stderr, "Failed to create the built employee object.\n");
    return EXIT_FAILURE;
  }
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
  if (built == NULL) {
    fprintf(stderr, "Failed to create the built document.\n");
    json_destroy(employee);
    return EXIT_FAILURE;
  }
  struct json *employee_member = json_object("employee", employee);
  refused_count += json_push(built, employee_member);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(built);
    return EXIT_FAILURE;
  }

  // Decode the same document from text.
  struct json *decoded = json_decode("{\"employee\":{\"name\":\"John\",\"age\":30,\"city\":\"New York\"}}");
  if (decoded == NULL) {
    fprintf(stderr, "Failed to decode the built document's text.\n");
    json_destroy(built);
    return EXIT_FAILURE;
  }

  // The built document finds the nodes of the decoded one: the same type and
  // the same value at each path through "employee".
  if (check_built_document_finds_its_nodes(built) == EXIT_FAILURE) {
    json_destroy(decoded);
    json_destroy(built);
    return EXIT_FAILURE;
  }

  // The built employee object, one node without a key, finds its own members:
  // the issue's reproduction, where the lookup returned NULL.
  if (check_employee_object_finds_its_members(employee) == EXIT_FAILURE) {
    json_destroy(decoded);
    json_destroy(built);
    return EXIT_FAILURE;
  }

  // The decoded document finds the same nodes for the same paths.
  if (check_decoded_document_finds_its_nodes(decoded) == EXIT_FAILURE) {
    json_destroy(decoded);
    json_destroy(built);
    return EXIT_FAILURE;
  }

  // Clean up allocated memory.
  json_destroy(decoded);
  json_destroy(built);

  return EXIT_SUCCESS;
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
 *   EXIT_SUCCESS if every element's member is found in that element,
 *   otherwise EXIT_FAILURE.
 */
static int check_object_element_members_are_found(void) {
  // Decode an array of two objects: the first holds "a", the second "b".
  struct json *decoded_array = json_decode("[{\"a\":\"x\"},{\"b\":2}]");
  if (decoded_array == NULL) {
    fprintf(stderr, "Failed to decode the JSON array of objects.\n");
    return EXIT_FAILURE;
  }

  // The first element, the node without a key whose value is the chain of
  // its members: the search must find "a" in it.
  struct json *first_element = json_find_node_by_index(decoded_array, 0);
  if (first_element == NULL) {
    fprintf(stderr, "Failed to find the first element of the JSON array.\n");
    json_destroy(decoded_array);
    return EXIT_FAILURE;
  }
  if (check_string_at_path(first_element, "a", "x") == EXIT_FAILURE) {
    json_destroy(decoded_array);
    return EXIT_FAILURE;
  }
  // "b" is the second element's member: the search must not find it in the
  // first element.
  if (check_not_found_at_path(first_element, "b", "The lookup of 'b' in the first element") == EXIT_FAILURE) {
    json_destroy(decoded_array);
    return EXIT_FAILURE;
  }

  // The second element finds its own member, with its value.
  struct json *second_element = json_find_node_by_index(decoded_array, 1);
  if (second_element == NULL) {
    fprintf(stderr, "Failed to find the second element of the JSON array.\n");
    json_destroy(decoded_array);
    return EXIT_FAILURE;
  }
  if (check_number_at_path(second_element, "b", 2.0) == EXIT_FAILURE) {
    json_destroy(decoded_array);
    return EXIT_FAILURE;
  }

  // Clean up allocated memory.
  json_destroy(decoded_array);

  return EXIT_SUCCESS;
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
 *   EXIT_SUCCESS if both members are found by their index and the other
 *   lookups find nothing, otherwise EXIT_FAILURE.
 */
static int check_object_member_by_index(void) {
  // Decode the object whose keys are the digits 0 and 1.
  struct json *decoded = json_decode("{\"0\":\"x\",\"1\":2}");
  if (decoded == NULL) {
    fprintf(stderr, "Failed to decode the JSON object with digit keys.\n");
    return EXIT_FAILURE;
  }
  // The member at index 0 is the string "x".
  struct json *first_member = json_find_node_by_index(decoded, 0);
  if (first_member == NULL || first_member->type != JSON_STRING || first_member->value == NULL) {
    fprintf(stderr, "Failed to find the string member at index 0.\n");
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  const char *first_value = (const char *)first_member->value;
  if (strcmp(first_value, "x") != 0) {
    fprintf(stderr, "The member at index 0 is '%s', not 'x'.\n", first_value);
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  // The member at index 1 is the number 2.
  struct json *second_member = json_find_node_by_index(decoded, 1);
  if (second_member == NULL || second_member->type != JSON_NUMBER || second_member->value == NULL) {
    fprintf(stderr, "Failed to find the number member at index 1.\n");
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  double *second_value = (double *)second_member->value;
  if (*second_value != 2.0) {
    fprintf(stderr, "The member at index 1 is %lf, not 2.\n", *second_value);
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  // An index that is not a key finds nothing.
  if (check_not_found_at_index(decoded, 2, "The lookup of index 2, which is not a key") == EXIT_FAILURE) {
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  // The negative index finds nothing either.
  if (check_not_found_at_index(decoded, -1, "The lookup of the negative index -1") == EXIT_FAILURE) {
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  // Clean up allocated memory.
  json_destroy(decoded);
  printf("json_find_node_by_index found the object members by their index's digits.\n");
  return EXIT_SUCCESS;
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
 *   EXIT_SUCCESS if json_get_array finds only the array member, otherwise
 *   EXIT_FAILURE.
 */
static int check_json_get_array(struct json *decoded) {
  // The array member is found with its type.
  struct json *array = json_get_array(decoded, "arr");
  if (array == NULL || array->type != JSON_ARRAY) {
    fprintf(stderr, "json_get_array did not find the array member.\n");
    return EXIT_FAILURE;
  }
  // The number member is of another type: NULL.
  if (json_get_array(decoded, "n") != NULL) {
    fprintf(stderr, "json_get_array returned the number member.\n");
    return EXIT_FAILURE;
  }
  // The missing path finds nothing.
  if (json_get_array(decoded, "missing") != NULL) {
    fprintf(stderr, "json_get_array returned a node for the missing path.\n");
    return EXIT_FAILURE;
  }
  // The NULL object is refused.
  if (json_get_array(NULL, "arr") != NULL) {
    fprintf(stderr, "json_get_array did not refuse the NULL object.\n");
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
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
 *   EXIT_SUCCESS if json_get_object finds only the object member, otherwise
 *   EXIT_FAILURE.
 */
static int check_json_get_object(struct json *decoded) {
  // The object member is found with its type.
  struct json *object = json_get_object(decoded, "o");
  if (object == NULL || object->type != JSON_OBJECT) {
    fprintf(stderr, "json_get_object did not find the object member.\n");
    return EXIT_FAILURE;
  }
  // The string member is of another type: NULL.
  if (json_get_object(decoded, "s") != NULL) {
    fprintf(stderr, "json_get_object returned the string member.\n");
    return EXIT_FAILURE;
  }
  // The missing path finds nothing.
  if (json_get_object(decoded, "missing") != NULL) {
    fprintf(stderr, "json_get_object returned a node for the missing path.\n");
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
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
 *   EXIT_SUCCESS if json_get_number finds only the number member's value,
 *   otherwise EXIT_FAILURE.
 */
static int check_json_get_number(struct json *decoded) {
  // The number member's value is found.
  void *number = json_get_number(decoded, "n");
  if (number == NULL) {
    fprintf(stderr, "json_get_number did not find the number member.\n");
    return EXIT_FAILURE;
  }
  // The value is the number 5.
  double *number_value = (double *)number;
  if (*number_value != 5.0) {
    fprintf(stderr, "The number member is %lf, not 5.\n", *number_value);
    return EXIT_FAILURE;
  }
  // The string member is of another type: NULL.
  if (json_get_number(decoded, "s") != NULL) {
    fprintf(stderr, "json_get_number returned the string member.\n");
    return EXIT_FAILURE;
  }
  // The missing path finds nothing.
  if (json_get_number(decoded, "missing") != NULL) {
    fprintf(stderr, "json_get_number returned a value for the missing path.\n");
    return EXIT_FAILURE;
  }
  // The NULL object is refused.
  if (json_get_number(NULL, "n") != NULL) {
    fprintf(stderr, "json_get_number did not refuse the NULL object.\n");
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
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
 *   EXIT_SUCCESS if json_get_number_string finds only the string member's
 *   value, otherwise EXIT_FAILURE.
 */
static int check_json_get_number_string(struct json *decoded) {
  // The string member's value is found.
  void *text = json_get_number_string(decoded, "s");
  if (text == NULL) {
    fprintf(stderr, "json_get_number_string did not find the string member.\n");
    return EXIT_FAILURE;
  }
  // The value is the text "text".
  const char *text_value = (const char *)text;
  if (strcmp(text_value, "text") != 0) {
    fprintf(stderr, "The string member is '%s', not 'text'.\n", text_value);
    return EXIT_FAILURE;
  }
  // The number member is of another type: NULL.
  if (json_get_number_string(decoded, "n") != NULL) {
    fprintf(stderr, "json_get_number_string returned the number member.\n");
    return EXIT_FAILURE;
  }
  // The missing path finds nothing.
  if (json_get_number_string(decoded, "missing") != NULL) {
    fprintf(stderr, "json_get_number_string returned a value for the missing path.\n");
    return EXIT_FAILURE;
  }
  // The NULL object is refused.
  if (json_get_number_string(NULL, "s") != NULL) {
    fprintf(stderr, "json_get_number_string did not refuse the NULL object.\n");
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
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
 *   EXIT_SUCCESS if every function finds only its documented type, otherwise
 *   EXIT_FAILURE.
 */
static int check_retrieval_functions(void) {
  // Decode the object with one member of each type:
  // {"s":"text","n":5,"o":{"a":1},"arr":[1,2]}.
  struct json *decoded = json_decode("{\"s\":\"text\",\"n\":5,\"o\":{\"a\":1},\"arr\":[1,2]}");
  if (decoded == NULL) {
    fprintf(stderr, "Failed to decode the JSON object with one member of each type.\n");
    return EXIT_FAILURE;
  }
  // json_get_array finds the array member only.
  if (check_json_get_array(decoded) == EXIT_FAILURE) {
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  // json_get_object finds the object member only.
  if (check_json_get_object(decoded) == EXIT_FAILURE) {
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  // json_get_number finds the number member's value only.
  if (check_json_get_number(decoded) == EXIT_FAILURE) {
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  // json_get_number_string finds the string member's value only.
  if (check_json_get_number_string(decoded) == EXIT_FAILURE) {
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  // Clean up allocated memory.
  json_destroy(decoded);
  printf("The retrieval functions found only the node type they document.\n");
  return EXIT_SUCCESS;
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
 *   EXIT_SUCCESS if every lookup gives the expected result, otherwise
 *   EXIT_FAILURE.
 */
static int check_employee_node_lookups(struct json *employee) {
  // Find the node at each path; the paths have two segments, and
  // json_find_node must split them on '.' only.
  if (check_string_at_path(employee, "employee.name", "John") == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_number_at_path(employee, "employee.age", 30.0) == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_string_at_path(employee, "employee.city", "New York") == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // A NULL object and a NULL path return NULL instead of crashing.
  if (check_not_found_at_path(NULL, "a", "The lookup in a NULL object") == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_not_found_at_path(employee, NULL, "The lookup of a NULL path") == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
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
 *   EXIT_SUCCESS if both lookups find nothing, otherwise EXIT_FAILURE.
 */
static int check_lookups_that_find_nothing(void) {
  // An empty object has no members, so no path finds a node in it.
  struct json *empty_object = json_empty_object();
  if (empty_object == NULL) {
    fprintf(stderr, "Failed to create an empty JSON object.\n");
    return EXIT_FAILURE;
  }
  if (check_not_found_at_path(empty_object, "a", "The lookup in an empty object") == EXIT_FAILURE) {
    json_destroy(empty_object);
    return EXIT_FAILURE;
  }
  json_destroy(empty_object);

  // A decoded object whose "items" key holds an array: a path segment cannot
  // reach an array's element, so the lookup returns NULL instead of reading a
  // node without a key.
  struct json *decoded = json_decode("{\"items\":[10]}");
  if (decoded == NULL) {
    fprintf(stderr, "Failed to decode the JSON object.\n");
    return EXIT_FAILURE;
  }
  if (check_not_found_at_path(decoded, "items.0", "The lookup of 'items.0' through an array") == EXIT_FAILURE) {
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  json_destroy(decoded);
  return EXIT_SUCCESS;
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
 *   EXIT_SUCCESS if the elements are found and the other indexes find
 *   nothing, otherwise EXIT_FAILURE.
 */
static int check_array_element_lookups(void) {
  // An array's element, reached by its index instead of a path: decode an
  // object whose "items" key holds [10,20], take the array with
  // json_get_array, and find its elements 0 and 1, with their values.
  struct json *decoded_with_array = json_decode("{\"items\":[10,20]}");
  if (decoded_with_array == NULL) {
    fprintf(stderr, "Failed to decode the JSON object with an array.\n");
    return EXIT_FAILURE;
  }
  struct json *items = json_get_array(decoded_with_array, "items");
  if (items == NULL) {
    fprintf(stderr, "Failed to find the array at 'items'.\n");
    json_destroy(decoded_with_array);
    return EXIT_FAILURE;
  }
  if (check_element_at_index(items, 0, 10.0) == EXIT_FAILURE) {
    json_destroy(decoded_with_array);
    return EXIT_FAILURE;
  }
  if (check_element_at_index(items, 1, 20.0) == EXIT_FAILURE) {
    json_destroy(decoded_with_array);
    return EXIT_FAILURE;
  }
  // An index past the last element finds nothing.
  if (check_not_found_at_index(items, 2, "The lookup of index 2, past the last element") == EXIT_FAILURE) {
    json_destroy(decoded_with_array);
    return EXIT_FAILURE;
  }
  // A negative index finds nothing.
  if (check_not_found_at_index(items, -1, "The lookup of the negative index -1") == EXIT_FAILURE) {
    json_destroy(decoded_with_array);
    return EXIT_FAILURE;
  }
  json_destroy(decoded_with_array);
  return EXIT_SUCCESS;
}

/**
 * Check that index 0 of an empty array finds nothing.
 *
 * The decoder cannot decode an empty array, so the check builds the empty
 * array with json_array(), owns it, and destroys it.
 *
 * @return int
 *   EXIT_SUCCESS if the lookup finds nothing, otherwise EXIT_FAILURE.
 */
static int check_empty_array_index_lookup(void) {
  // Index 0 of an empty array finds nothing. The decoder cannot decode an
  // empty array, so the empty array is built with json_array().
  struct json *empty_array = json_array();
  if (empty_array == NULL) {
    fprintf(stderr, "Failed to create an empty JSON array.\n");
    return EXIT_FAILURE;
  }
  if (check_not_found_at_index(empty_array, 0, "The lookup of index 0 in an empty array") == EXIT_FAILURE) {
    json_destroy(empty_array);
    return EXIT_FAILURE;
  }
  json_destroy(empty_array);
  return EXIT_SUCCESS;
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
 *   EXIT_SUCCESS if both lookups give the expected result, otherwise
 *   EXIT_FAILURE.
 */
static int check_path_segment_rules(struct json *employee) {
  // Empty segments are skipped, so "employee..name" finds the same node as
  // "employee.name".
  if (check_string_at_path(employee, "employee..name", "John") == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // A segment that is a prefix of a key finds nothing: the key must have the
  // segment's length and characters.
  if (check_not_found_at_path(employee, "employee.nam", "The lookup of a key prefix") == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_json_iterator_unit_tests(void) {
  // Build the employee object the lookups search: a key node "employee"
  // whose children are the "name", "age" and "city" key nodes.
  struct json *employee = build_employee_object();
  if (employee == NULL) {
    fprintf(stderr, "Failed to create JSON object.\n");
    return EXIT_FAILURE;
  }

  // The employee node's lookups: the two-segment paths, the NULL object and
  // the NULL path.
  if (check_employee_node_lookups(employee) == EXIT_FAILURE) {
    json_destroy(employee);
    return EXIT_FAILURE;
  }

  // The lookups that find no node: the empty object and the array.
  if (check_lookups_that_find_nothing() == EXIT_FAILURE) {
    json_destroy(employee);
    return EXIT_FAILURE;
  }

  // The array's elements, reached by their index instead of a path.
  if (check_array_element_lookups() == EXIT_FAILURE) {
    json_destroy(employee);
    return EXIT_FAILURE;
  }

  // Index 0 of an empty array finds nothing.
  if (check_empty_array_index_lookup() == EXIT_FAILURE) {
    json_destroy(employee);
    return EXIT_FAILURE;
  }

  // The path segment rules: the empty segment and the key prefix.
  if (check_path_segment_rules(employee) == EXIT_FAILURE) {
    json_destroy(employee);
    return EXIT_FAILURE;
  }

  // A built object, one node without a key whose value is the chain of its
  // members, and its decoded version find the same nodes for every path, and
  // the members of a decoded array's object elements are found (#38).
  if (check_built_and_decoded_find_same_nodes() == EXIT_FAILURE) {
    json_destroy(employee);
    return EXIT_FAILURE;
  }
  if (check_object_element_members_are_found() == EXIT_FAILURE) {
    json_destroy(employee);
    return EXIT_FAILURE;
  }

  // An object member is found by its index's digits, as the lookup's doc
  // says: on any node that is not an array, the index is a key (#16).
  if (check_object_member_by_index() == EXIT_FAILURE) {
    json_destroy(employee);
    return EXIT_FAILURE;
  }

  // The retrieval functions find only the node type they document (#16).
  if (check_retrieval_functions() == EXIT_FAILURE) {
    json_destroy(employee);
    return EXIT_FAILURE;
  }

  // Clean up allocated memory.
  json_destroy(employee);

  return EXIT_SUCCESS;
}
