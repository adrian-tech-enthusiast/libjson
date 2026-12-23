#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strutils.h>
#include <allocator.h>
#include "../include/json.h"
#include "json_builder_unit_tests.h"

/**
 * Check one json_object_number_string call: the node it builds, the key it
 * holds and the string its value node holds, then free the node.
 *
 * The check passes when the call builds an object node with the key and a
 * string value node holding the number's conversion. The memory checks that
 * run the tests fail the run while the string st_ldtos allocates inside the
 * builder leaks.
 *
 * @param const char *key
 *   The key every call uses.
 * @param const double number
 *   The number every call converts.
 * @param const char *expected_string
 *   The text st_ldtos gives for the number; the value node must hold this text.
 *
 * @return int
 *   EXIT_SUCCESS if the node holds the key and the conversion, otherwise
 *   EXIT_FAILURE.
 */
static int check_json_object_number_string_call(const char *key, const double number, const char *expected_string) {
  // Build the object; the call must succeed.
  struct json *object = json_object_number_string(key, number);
  if (object == NULL) {
    fprintf(stderr, "Error: json_object_number_string returned NULL.\n");
    return EXIT_FAILURE;
  }
  // The node must be an object.
  if (object->type != JSON_OBJECT) {
    fprintf(stderr, "Error: json_object_number_string did not build an object node.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // The node must hold the key.
  if (object->key == NULL || strcmp(object->key, key) != 0) {
    fprintf(stderr, "Error: json_object_number_string did not store the key '%s'.\n", key);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // The value node must be a string holding the number's conversion.
  struct json *value = (struct json *)object->value;
  if (value == NULL || value->type != JSON_STRING || value->value == NULL) {
    fprintf(stderr, "Error: json_object_number_string did not build the string value node.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  const char *stored_string = (const char *)value->value;
  if (strcmp(stored_string, expected_string) != 0) {
    fprintf(stderr, "Error: json_object_number_string stored '%s'; expected '%s'.\n", stored_string, expected_string);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Free the node; the conversion's own string is freed inside the builder.
  json_destroy(object);
  return EXIT_SUCCESS;
}

/**
 * Check that repeated json_object_number_string calls leave nothing behind:
 * the issue's reproduction calls the builder three times with the same key
 * and number, 0.5, and destroys each result.
 *
 * The check passes when every call builds the node and json_destroy frees
 * it. The memory checks that run the tests - CI's LeakSanitizer run and
 * Valgrind's Memcheck - fail the run while the string st_ldtos allocates
 * inside the builder leaks, one block per call.
 *
 * @return int
 *   EXIT_SUCCESS if every call builds the node and the check frees it,
 *   otherwise EXIT_FAILURE.
 */
static int check_json_object_number_string_repeated_calls(void) {
  // The key and the number of the reproduction.
  const char *key = "lr";
  const double number = 0.5;
  // The number of calls the reproduction makes.
  const int call_count = 3;
  // The string the number converts to; every value node must hold this text.
  // The test compares with st_ldtos' own output, so it pins the builder's
  // contract without copying the conversion's format from the dependency.
  char *expected_string = st_ldtos(number);
  if (expected_string == NULL) {
    fprintf(stderr, "Error: st_ldtos(%g) returned NULL.\n", number);
    return EXIT_FAILURE;
  }
  // Loop through the calls: build, check and free one node per call.
  for (int i = 0; i < call_count; ++i) {
    if (check_json_object_number_string_call(key, number, expected_string) == EXIT_FAILURE) {
      allocator_free(expected_string);
      return EXIT_FAILURE;
    }
  }
  // Free the expected string; the test owns it.
  allocator_free(expected_string);
  // Print results.
  printf("json_object_number_string built %d nodes with the key '%s'; every node was destroyed.\n", call_count, key);
  return EXIT_SUCCESS;
}

/**
 * Check that json_string builds a string node holding its own copy of the
 * text.
 *
 * The check builds a node from a stack buffer, changes the buffer after the
 * call, and requires the node to still hold the original text: the node owns
 * its value, so it must hold a copy, not a pointer to the caller's text. The
 * node must be a string with no key and no sibling links.
 *
 * @return int
 *   EXIT_SUCCESS if the node holds its own copy of the text, otherwise
 *   EXIT_FAILURE.
 */
static int check_json_string(void) {
  // The source text; the node must hold a copy of it.
  char text[] = "hello";
  // Build the node; the call must succeed.
  struct json *node = json_string(text);
  if (node == NULL) {
    fprintf(stderr, "Error: json_string returned NULL.\n");
    return EXIT_FAILURE;
  }
  // The node must be a string.
  if (node->type != JSON_STRING) {
    fprintf(stderr, "Error: json_string did not build a string node.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  // The node must hold no key and no sibling links.
  if (node->key != NULL || node->next != NULL || node->prev != NULL) {
    fprintf(stderr, "Error: json_string built a node with a key or a sibling.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  // Change the source text; the node's copy must not change.
  text[0] = 'H';
  // The node must still hold the original text.
  if (node->value == NULL) {
    fprintf(stderr, "Error: json_string built a node without a value.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  const char *stored_text = (const char *)node->value;
  if (strcmp(stored_text, "hello") != 0) {
    fprintf(stderr, "Error: json_string stored '%s'; expected 'hello'.\n", stored_text);
    json_destroy(node);
    return EXIT_FAILURE;
  }
  // Free the node; it frees its own copy of the text.
  json_destroy(node);
  // Print results.
  printf("json_string built a string node holding its own copy of the text.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_bool builds a boolean node holding the value it is given.
 *
 * The check builds one node per value of the table, 1 and 0, and requires a
 * boolean node holding the same int. The memory checks that run the tests
 * fail the run while any node leaks.
 *
 * @return int
 *   EXIT_SUCCESS if every node holds its value, otherwise EXIT_FAILURE.
 */
static int check_json_bool(void) {
  // The boolean values to build: 1 and 0, the two the encoder reads.
  const int values[] = {1, 0};
  // The number of values in the table.
  const size_t value_count = sizeof(values) / sizeof(values[0]);
  // Loop through the values.
  for (size_t i = 0; i < value_count; ++i) {
    // Build the node; the call must succeed.
    struct json *node = json_bool(values[i]);
    if (node == NULL) {
      fprintf(stderr, "Error: json_bool returned NULL.\n");
      return EXIT_FAILURE;
    }
    // The node must be a boolean.
    if (node->type != JSON_BOOLEAN) {
      fprintf(stderr, "Error: json_bool did not build a boolean node.\n");
      json_destroy(node);
      return EXIT_FAILURE;
    }
    // The node must hold no key and no sibling links.
    if (node->key != NULL || node->next != NULL || node->prev != NULL) {
      fprintf(stderr, "Error: json_bool built a node with a key or a sibling.\n");
      json_destroy(node);
      return EXIT_FAILURE;
    }
    // The node must carry the value.
    if (node->value == NULL) {
      fprintf(stderr, "Error: json_bool built a node without a value.\n");
      json_destroy(node);
      return EXIT_FAILURE;
    }
    int *stored_value = (int *)node->value;
    if (*stored_value != values[i]) {
      fprintf(stderr, "Error: json_bool stored %d; expected %d.\n", *stored_value, values[i]);
      json_destroy(node);
      return EXIT_FAILURE;
    }
    // Free the node; it frees its own value.
    json_destroy(node);
  }
  // Print results.
  printf("json_bool built %zu boolean nodes; every node was destroyed.\n", value_count);
  return EXIT_SUCCESS;
}

/**
 * Check that json_null builds a null node without a value.
 *
 * A null node carries no value by design: its value is NULL, and the node
 * must hold no key and no sibling links either.
 *
 * @return int
 *   EXIT_SUCCESS if the node is null without a value, otherwise
 *   EXIT_FAILURE.
 */
static int check_json_null(void) {
  // Build the node; the call must succeed.
  struct json *node = json_null();
  if (node == NULL) {
    fprintf(stderr, "Error: json_null returned NULL.\n");
    return EXIT_FAILURE;
  }
  // The node must be null.
  if (node->type != JSON_NULL) {
    fprintf(stderr, "Error: json_null did not build a null node.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  // The null node must carry no value.
  if (node->value != NULL) {
    fprintf(stderr, "Error: json_null built a node with a value.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  // The node must hold no key and no sibling links.
  if (node->key != NULL || node->next != NULL || node->prev != NULL) {
    fprintf(stderr, "Error: json_null built a node with a key or a sibling.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  // Free the node.
  json_destroy(node);
  // Print results.
  printf("json_null built a null node without a value.\n");
  return EXIT_SUCCESS;
}

/**
 * Check one json_number_string call: the string node it builds and the text
 * its value holds.
 *
 * The check passes when the call builds a string node with no key and no
 * sibling links, holding the number's conversion. The test compares with
 * st_ldtos' own output, so it pins the builder's contract without copying the
 * conversion's format from the dependency.
 *
 * @param const double number
 *   The number the call converts.
 *
 * @return int
 *   EXIT_SUCCESS if the node holds the conversion, otherwise EXIT_FAILURE.
 */
static int check_json_number_string_call(const double number) {
  // The text st_ldtos gives for the number; the node must hold this text.
  char *expected_text = st_ldtos(number);
  if (expected_text == NULL) {
    fprintf(stderr, "Error: st_ldtos(%g) returned NULL.\n", number);
    return EXIT_FAILURE;
  }
  // Build the node; the call must succeed.
  struct json *node = json_number_string(number);
  if (node == NULL) {
    fprintf(stderr, "Error: json_number_string returned NULL.\n");
    allocator_free(expected_text);
    return EXIT_FAILURE;
  }
  // The node must be a string.
  if (node->type != JSON_STRING) {
    fprintf(stderr, "Error: json_number_string did not build a string node.\n");
    json_destroy(node);
    allocator_free(expected_text);
    return EXIT_FAILURE;
  }
  // The node must hold no key and no sibling links.
  if (node->key != NULL || node->next != NULL || node->prev != NULL) {
    fprintf(stderr, "Error: json_number_string built a node with a key or a sibling.\n");
    json_destroy(node);
    allocator_free(expected_text);
    return EXIT_FAILURE;
  }
  // The node must hold the number's conversion.
  if (node->value == NULL) {
    fprintf(stderr, "Error: json_number_string built a node without a value.\n");
    json_destroy(node);
    allocator_free(expected_text);
    return EXIT_FAILURE;
  }
  const char *stored_text = (const char *)node->value;
  if (strcmp(stored_text, expected_text) != 0) {
    fprintf(stderr, "Error: json_number_string stored '%s'; expected '%s'.\n", stored_text, expected_text);
    json_destroy(node);
    allocator_free(expected_text);
    return EXIT_FAILURE;
  }
  // Free the node and the expected text; the test owns the text.
  json_destroy(node);
  allocator_free(expected_text);
  return EXIT_SUCCESS;
}

/**
 * Check that json_number_string builds a string node holding the number's
 * conversion.
 *
 * The check loops through the numbers of the table: exact decimals and one
 * tenth, which the conversion writes with its full precision. The memory
 * checks that run the tests fail the run while the conversion's string
 * leaks, one block per call.
 *
 * @return int
 *   EXIT_SUCCESS if every node holds its conversion, otherwise
 *   EXIT_FAILURE.
 */
static int check_json_number_string(void) {
  // The numbers to convert.
  const double numbers[] = {2.5, -0.5, 0.1};
  // The number of values in the table.
  const size_t number_count = sizeof(numbers) / sizeof(numbers[0]);
  // Loop through the numbers.
  for (size_t i = 0; i < number_count; ++i) {
    if (check_json_number_string_call(numbers[i]) == EXIT_FAILURE) {
      return EXIT_FAILURE;
    }
  }
  // Print results.
  printf("json_number_string built %zu string nodes holding the st_ldtos conversion.\n", number_count);
  return EXIT_SUCCESS;
}

/**
 * Check one node json_create built: the type, the value pointer, and the
 * empty key and sibling links; then free the node.
 *
 * The caller checks the node for NULL first, because a NULL node never took
 * the value, which the caller must free; this check frees the node itself on
 * every path, since a node that exists owns its value.
 *
 * @param struct json *node
 *   The node the create call returned; not NULL.
 * @param const enum json_type expected_type
 *   The type the node must hold.
 * @param const void *expected_value
 *   The heap value pointer the node must hold.
 *
 * @return int
 *   EXIT_SUCCESS if the node holds the type, the value and no key or
 *   siblings, otherwise EXIT_FAILURE.
 */
static int check_created_node_and_free(struct json *node, const enum json_type expected_type, const void *expected_value) {
  // The node must hold the type and the value pointer.
  if (node->type != expected_type || node->value != expected_value) {
    fprintf(stderr, "Error: json_create did not store the type or the value.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  // The node must hold no key and no sibling links.
  if (node->key != NULL || node->next != NULL || node->prev != NULL) {
    fprintf(stderr, "Error: json_create stored a key or a sibling link.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  // The check passed: free the node with its value.
  json_destroy(node);
  return EXIT_SUCCESS;
}

/**
 * Check that json_create builds a node with the fields it must set: the
 * type, the value pointer, and NULL key and sibling links.
 *
 * The check builds a number node with one heap double, a boolean node with
 * one heap int, and a null node with no value, the shapes the builders
 * themselves use; a node that exists owns its value, so a failed create must
 * not leak it.
 *
 * @return int
 *   EXIT_SUCCESS if every node holds its fields, otherwise EXIT_FAILURE.
 */
static int check_json_create(void) {
  // The number value: one heap double, as json_number builds.
  double *number_value = allocator_allocate(1, sizeof(double));
  if (number_value == NULL) {
    fprintf(stderr, "Error: the number value allocation failed.\n");
    return EXIT_FAILURE;
  }
  *number_value = 3.5;
  struct json *number_node = json_create(JSON_NUMBER, number_value);
  if (number_node == NULL) {
    fprintf(stderr, "Error: json_create returned NULL.\n");
    allocator_free(number_value);
    return EXIT_FAILURE;
  }
  if (check_created_node_and_free(number_node, JSON_NUMBER, number_value) == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // The boolean value: one heap int, as json_bool builds.
  int *boolean_value = allocator_allocate(1, sizeof(int));
  if (boolean_value == NULL) {
    fprintf(stderr, "Error: the boolean value allocation failed.\n");
    return EXIT_FAILURE;
  }
  *boolean_value = 1;
  struct json *boolean_node = json_create(JSON_BOOLEAN, boolean_value);
  if (boolean_node == NULL) {
    fprintf(stderr, "Error: json_create returned NULL.\n");
    allocator_free(boolean_value);
    return EXIT_FAILURE;
  }
  if (check_created_node_and_free(boolean_node, JSON_BOOLEAN, boolean_value) == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // The null value: NULL, as json_null builds.
  struct json *null_node = json_create(JSON_NULL, NULL);
  if (null_node == NULL) {
    fprintf(stderr, "Error: json_create returned NULL.\n");
    return EXIT_FAILURE;
  }
  if (check_created_node_and_free(null_node, JSON_NULL, NULL) == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Print results.
  printf("json_create built the number, boolean and null nodes; every node was destroyed.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_push_multiple adds every item to the container in order.
 *
 * The check builds an array, pushes three number nodes with the call, and
 * encodes the array: the encoded text pins the order the call added the
 * items in. The memory checks that run the tests fail the run while any node
 * leaks.
 *
 * @return int
 *   EXIT_SUCCESS if the call reports success and the array holds the items
 *   in order, otherwise EXIT_FAILURE.
 */
static int check_json_push_multiple_success(void) {
  // Build the three number items; the container takes ownership of each.
  struct json *first_item = json_number(1);
  struct json *second_item = json_number(2);
  struct json *third_item = json_number(3);
  if (first_item == NULL || second_item == NULL || third_item == NULL) {
    fprintf(stderr, "Error: the number items allocation failed.\n");
    json_destroy(first_item);
    json_destroy(second_item);
    json_destroy(third_item);
    return EXIT_FAILURE;
  }
  // Build the array that receives the items.
  struct json *array = json_array();
  if (array == NULL) {
    fprintf(stderr, "Error: json_array returned NULL.\n");
    json_destroy(first_item);
    json_destroy(second_item);
    json_destroy(third_item);
    return EXIT_FAILURE;
  }
  // Push the items; the call must report success.
  struct json *items[] = {first_item, second_item, third_item};
  if (json_push_multiple(array, items, 3) != 0) {
    fprintf(stderr, "Error: json_push_multiple did not report success.\n");
    json_destroy(array);
    return EXIT_FAILURE;
  }
  // The array must hold the items in the order the call pushed them.
  char expected[] = "[1,2,3]";
  char *encoded = json_encode(array);
  if (encoded == NULL) {
    fprintf(stderr, "Error: json_encode returned NULL.\n");
    json_destroy(array);
    return EXIT_FAILURE;
  }
  if (strcmp(encoded, expected) != 0) {
    fprintf(stderr, "Error: the array encodes to '%s', not '%s'.\n", encoded, expected);
    allocator_free(encoded);
    json_destroy(array);
    return EXIT_FAILURE;
  }
  // Clean up allocated memory.
  allocator_free(encoded);
  json_destroy(array);
  // Print results.
  printf("json_push_multiple added three items to the array in order.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_push_multiple reports the failures it must refuse.
 *
 * A NULL container, NULL items, and a NULL item in the array must all
 * return 1, the return the header documents for any failed addition. With a
 * NULL item, the items before it are added and the call takes them; the
 * item at and after the NULL slot is never taken, so the test frees it.
 *
 * @return int
 *   EXIT_SUCCESS if every refusal returns 1, otherwise EXIT_FAILURE.
 */
static int check_json_push_multiple_failures(void) {
  // A NULL container refuses the items.
  if (json_push_multiple(NULL, NULL, 0) != 1) {
    fprintf(stderr, "Error: json_push_multiple did not refuse a NULL container.\n");
    return EXIT_FAILURE;
  }
  // Build the object the two checks below push into.
  struct json *object = json_empty_object();
  if (object == NULL) {
    fprintf(stderr, "Error: json_empty_object returned NULL.\n");
    return EXIT_FAILURE;
  }
  // NULL items refuse the call; the object stays empty.
  if (json_push_multiple(object, NULL, 3) != 1) {
    fprintf(stderr, "Error: json_push_multiple did not refuse NULL items.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // A NULL item in the array refuses the call.
  struct json *first_item = json_number(1);
  struct json *last_item = json_number(3);
  if (first_item == NULL || last_item == NULL) {
    fprintf(stderr, "Error: the number items allocation failed.\n");
    json_destroy(first_item);
    json_destroy(last_item);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  struct json *items[] = {first_item, NULL, last_item};
  if (json_push_multiple(object, items, 3) != 1) {
    fprintf(stderr, "Error: json_push_multiple did not refuse a NULL item.\n");
    json_destroy(first_item);
    json_destroy(last_item);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // The call never took the last item: the test frees it.
  json_destroy(last_item);
  // The object owns the first item now: destroying it frees it.
  json_destroy(object);
  // Print results.
  printf("json_push_multiple refused a NULL container, NULL items and a NULL item.\n");
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_json_builder_unit_tests(void) {
  if (check_json_object_number_string_repeated_calls() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_string() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_bool() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_null() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_number_string() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_create() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_push_multiple_success() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_push_multiple_failures() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
