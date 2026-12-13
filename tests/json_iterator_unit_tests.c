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
  if (node->type != JSON_string || node->value == NULL) {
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
  if (node->type != JSON_number || node->value == NULL) {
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
 * {@inheritdoc}
 */
int run_json_iterator_unit_tests(void) {
  // Build the employee object used by the encode tests:
  // {
  //   "employee": {
  //     "name": "John",
  //     "age": 30,
  //     "city": "New York"
  //   }
  // }
  // The "employee" node holds its children in its value chain, and a decoded
  // object starts at its first key node, so each path below starts with the
  // "employee" key and has one more segment.
  struct json *employee = json_object("employee", NULL);
  if (employee == NULL) {
    fprintf(stderr, "Failed to create JSON object.\n");
    return EXIT_FAILURE;
  }
  // Add properties to the employee object.
  json_push(employee, json_object_string("name", "John"));
  json_push(employee, json_object_number("age", 30));
  json_push(employee, json_object_string("city", "New York"));

  // Find the node at each path; the paths have two segments, and
  // json_find_node must split them on '.' only.
  if (check_string_at_path(employee, "employee.name", "John") == EXIT_FAILURE) {
    json_destroy(employee);
    return EXIT_FAILURE;
  }
  if (check_number_at_path(employee, "employee.age", 30.0) == EXIT_FAILURE) {
    json_destroy(employee);
    return EXIT_FAILURE;
  }
  if (check_string_at_path(employee, "employee.city", "New York") == EXIT_FAILURE) {
    json_destroy(employee);
    return EXIT_FAILURE;
  }

  // Clean up allocated memory.
  json_destroy(employee);

  return EXIT_SUCCESS;
}
