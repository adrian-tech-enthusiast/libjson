#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/json.h"
#include "json_decode_unit_tests.h"

/**
 * Helper function to retrieve the value of a JSON node.
 *
 * This function finds a JSON node specified by the given path within the JSON object.
 * If the node or its value is not found, an error message is printed to stderr.
 *
 * @param struct json *json_object
 *   The JSON object from which to retrieve the node value.
 * @param const char *path
 *   The path to the desired JSON node, using '.' as a separator for nested nodes.
 *
 * @return void *
 *   The pointer to the value of the JSON node, or NULL if the node or its value is not found.
 */
static void *get_json_node_value(struct json *json_object, const char *path) {
  struct json *node = json_find_node(json_object, path, '.');
  if (node == NULL || node->value == NULL) {
    fprintf(stderr, "Failed to find or decode '%s' in JSON.\n", path);
    return NULL;
  }
  return node->value;
}

/**
 * Helper function to check JSON string values.
 *
 * This function retrieves the JSON node value for the specified path and compares it
 * with the expected string value. If the values match, it prints the decoded value.
 * If they do not match, an error message is printed to stderr.
 *
 * @param struct json *json_object
 *   The JSON object to check against.
 * @param const char *path
 *   The path to the JSON node containing the string value.
 * @param expected_value
 *   The expected string value of the JSON node.
 *
 * @return int
 *   EXIT_SUCCESS if the value matches the expected, otherwise EXIT_FAILURE.
 */
static int check_json_string(struct json *json_object, const char *path, const char *expected_value) {
  void *raw_value = get_json_node_value(json_object, path);
  if (raw_value == NULL) {
    return EXIT_FAILURE;
  }
  const char *decoded_value = (const char *)raw_value;
  if (strcmp(decoded_value, expected_value) != 0) {
    fprintf(stderr, "Decoded value '%s' for '%s' does not match expected value '%s'.\n", decoded_value, path, expected_value);
    return EXIT_FAILURE;
  }
  printf("Decoded value '%s' is: %s\n", path, decoded_value);
  return EXIT_SUCCESS;
}

/**
 * Helper function to check JSON double values.
 *
 * This function retrieves the JSON node value for the specified path and compares it
 * with the expected double value. If the values match, it prints the decoded value.
 * If they do not match, an error message is printed to stderr.
 *
 * @param struct json *json_object
 *   The JSON object to check against.
 * @param const char *path
 *   The path to the JSON node containing the double value.
 * @param expected_value
 *   The expected double value of the JSON node.
 *
 * @return int
 *   EXIT_SUCCESS if the value matches the expected, otherwise EXIT_FAILURE.
 */
static int check_json_double(struct json *json_object, const char *path, double expected_value) {
  void *raw_value = get_json_node_value(json_object, path);
  if (raw_value == NULL) {
    return EXIT_FAILURE;
  }
  double decoded_value = *((double *)raw_value);
  if (decoded_value != expected_value) {
    fprintf(stderr, "Decoded value '%lf' for '%s' does not match expected value '%lf'.\n", decoded_value, path, expected_value);
    return EXIT_FAILURE;
  }
  printf("Decoded value '%s' is: %lf\n", path, decoded_value);
  return EXIT_SUCCESS;
}

/**
 * Check that a decoded array keeps each of its object elements apart:
 * decode the document, encode the result back, and compare the two.
 *
 * A decoded object is the chain of its members, linked through next, the
 * same link the array elements use. An object element whose last link is
 * merged with the element after it encodes back as different text, or as
 * invalid JSON; the check fails when a document does not encode back
 * unchanged. Each decoded document is destroyed at the end of its case, so
 * the memory checks that run the tests fail the run while any node of it
 * leaks.
 *
 * @return int
 *   EXIT_SUCCESS if every document encodes back unchanged,
 *   otherwise EXIT_FAILURE.
 */
static int check_decoded_arrays_keep_objects_apart(void) {
  // Each row is a document to decode; every document must encode back
  // unchanged, so each row is also its own expected result.
  const char *documents[] = {
    // An array of two one-member objects: the second object's member must
    // not merge into the first object.
    "[{\"a\":1},{\"b\":2}]",
    // An object with two members followed by a number: the members must
    // stay inside their object element, and the number must stay a
    // separate element.
    "[{\"a\":1,\"b\":2},3]",
    // The array of objects as the value of an object member.
    "{\"x\":[{\"a\":1,\"b\":2},{\"c\":3}]}",
    // An array of a one-member and a two-member object, with string
    // values.
    "[{\"a\":\"x\"},{\"b\":\"y\",\"c\":\"z\"}]",
    // An array of objects that each hold an array, with string values.
    "[{\"a\":[\"x\",\"y\"]},{\"b\":[\"z\"]}]",
  };
  // The number of documents in the table.
  const size_t document_count = sizeof(documents) / sizeof(documents[0]);

  // Loop through the documents.
  for (size_t i = 0; i < document_count; ++i) {
    const char *document = documents[i];

    // Decode the document; the decode must succeed.
    struct json *decoded = json_decode(document);
    if (decoded == NULL) {
      fprintf(stderr, "Failed to decode '%s'.\n", document);
      return EXIT_FAILURE;
    }

    // Encode the decoded document back to text.
    char *encoded = json_encode(decoded);
    if (encoded == NULL) {
      fprintf(stderr, "Failed to encode the decoded '%s'.\n", document);
      json_destroy(decoded);
      return EXIT_FAILURE;
    }

    // The document must encode back unchanged: every object element must
    // encode as one element of the array.
    if (strcmp(encoded, document) != 0) {
      fprintf(stderr, "The decoded '%s' encodes back to '%s'.\n", document, encoded);
      free(encoded);
      json_destroy(decoded);
      return EXIT_FAILURE;
    }

    // Print the result.
    printf("Decoded '%s' and encoded it back unchanged.\n", document);

    // Clean up allocated memory.
    free(encoded);
    json_destroy(decoded);
  }

  return EXIT_SUCCESS;
}

/**
 * Helper function to check a decoded JSON boolean node.
 *
 * This function checks that the given node, decoded from a document, is a
 * boolean whose value equals the expected one. A boolean's value is one
 * heap int: 1 for true, 0 for false. The node is checked directly instead
 * of by path, because the value helpers of this file report a NULL value
 * as "not found", which cannot describe a node by its type alone.
 *
 * @param struct json *node
 *   The decoded JSON node to check, or NULL when decoding found no node.
 * @param const char *document
 *   The document the node was decoded from, for the failure message.
 * @param int expected_value
 *   The expected boolean value as int.
 *
 * @return int
 *   EXIT_SUCCESS if the node is the expected boolean, otherwise EXIT_FAILURE.
 */
static int check_json_boolean_node(struct json *node, const char *document, int expected_value) {
  // Check the node was decoded.
  if (node == NULL) {
    fprintf(stderr, "Failed to decode a node of '%s'.\n", document);
    return EXIT_FAILURE;
  }
  // Check the node holds a boolean.
  if (node->type != JSON_boolean) {
    fprintf(stderr, "The node of '%s' is not a boolean.\n", document);
    return EXIT_FAILURE;
  }
  // Check the node carries a value.
  if (node->value == NULL) {
    fprintf(stderr, "The boolean node of '%s' carries no value.\n", document);
    return EXIT_FAILURE;
  }
  // Read the node's value; a boolean's value is one heap int.
  int *decoded_value = (int *)node->value;
  if (*decoded_value != expected_value) {
    fprintf(stderr, "The boolean of '%s' is %d, not %d.\n", document, *decoded_value, expected_value);
    return EXIT_FAILURE;
  }
  // Print the result.
  printf("The boolean of '%s' is %d.\n", document, *decoded_value);
  return EXIT_SUCCESS;
}

/**
 * Helper function to check a decoded JSON null node.
 *
 * This function checks that the given node, decoded from a document, is
 * null. A null node carries no value: its value is NULL by design, so the
 * check reads the node's type only.
 *
 * @param struct json *node
 *   The decoded JSON node to check, or NULL when decoding found no node.
 * @param const char *document
 *   The document the node was decoded from, for the failure message.
 *
 * @return int
 *   EXIT_SUCCESS if the node is null, otherwise EXIT_FAILURE.
 */
static int check_json_null_node(struct json *node, const char *document) {
  // Check the node was decoded.
  if (node == NULL) {
    fprintf(stderr, "Failed to decode a node of '%s'.\n", document);
    return EXIT_FAILURE;
  }
  // Check the node holds null.
  if (node->type != JSON_null) {
    fprintf(stderr, "The node of '%s' is not null.\n", document);
    return EXIT_FAILURE;
  }
  // Print the result.
  printf("The node of '%s' is null.\n", document);
  return EXIT_SUCCESS;
}

/**
 * Check that documents holding booleans and nulls decode into the nodes
 * they describe.
 *
 * An object member written true or false must decode into a boolean node
 * whose value is the int 1 or 0, and an array element written null must
 * decode into a null node. The object's member is found by its key; an
 * array element has no key, so it is found by its position. Each decoded
 * document is destroyed at the end of its case, so the memory checks that
 * run the tests fail the run while any node of it leaks.
 *
 * @return int
 *   EXIT_SUCCESS if every document decodes into its nodes,
 *   otherwise EXIT_FAILURE.
 */
static int check_decoded_documents_hold_booleans_and_nulls(void) {
  // Decode the object whose member is the boolean true.
  const char *true_document = "{\"a\":true}";
  struct json *true_object = json_decode(true_document);
  if (true_object == NULL) {
    fprintf(stderr, "Failed to decode '%s'.\n", true_document);
    return EXIT_FAILURE;
  }
  // Find the member's node by its key.
  struct json *true_node = json_find_node(true_object, "a", '.');
  // Check the member is the boolean true, stored as the int 1.
  if (check_json_boolean_node(true_node, true_document, 1) == EXIT_FAILURE) {
    json_destroy(true_object);
    return EXIT_FAILURE;
  }
  // Clean up allocated memory.
  json_destroy(true_object);

  // Decode the array whose elements are null and the boolean false.
  const char *null_false_document = "[null,false]";
  struct json *null_false_array = json_decode(null_false_document);
  if (null_false_array == NULL) {
    fprintf(stderr, "Failed to decode '%s'.\n", null_false_document);
    return EXIT_FAILURE;
  }
  // Find the array's elements by their position; an element has no key.
  struct json *null_element = json_find_node_by_index(null_false_array, 0);
  struct json *false_element = json_find_node_by_index(null_false_array, 1);
  // Check the first element is null.
  if (check_json_null_node(null_element, null_false_document) == EXIT_FAILURE) {
    json_destroy(null_false_array);
    return EXIT_FAILURE;
  }
  // Check the second element is the boolean false, stored as the int 0.
  if (check_json_boolean_node(false_element, null_false_document, 0) == EXIT_FAILURE) {
    json_destroy(null_false_array);
    return EXIT_FAILURE;
  }
  // Clean up allocated memory.
  json_destroy(null_false_array);

  return EXIT_SUCCESS;
}

/**
 * {@inheritdoc}
 */
int run_json_decode_unit_tests(void) {
  // JSON string to be decoded.
  char json_string[] = "{\"employee\":{\"name\":\"John\",\"age\":30,\"city\":\"New York\"}}";

  // Print the raw JSON string.
  printf("Raw JSON: %s\n", json_string);

  // Decode the JSON string.
  struct json *json_object = json_decode(json_string);
  if (json_object == NULL) {
    fprintf(stderr, "Failed to decode JSON.\n");
    return EXIT_FAILURE;
  }

  // Check employee name
  if (check_json_string(json_object, "employee.name", "John") == EXIT_FAILURE) {
    json_destroy(json_object);
    return EXIT_FAILURE;
  }
  // Check employee age
  if (check_json_double(json_object, "employee.age", 30.0) == EXIT_FAILURE) {
    json_destroy(json_object);
    return EXIT_FAILURE;
  }
  // Check employee city
  if (check_json_string(json_object, "employee.city", "New York") == EXIT_FAILURE) {
    json_destroy(json_object);
    return EXIT_FAILURE;
  }

  // Clean up allocated memory.
  json_destroy(json_object);

  // Check that a decoded array keeps each of its object elements apart.
  if (check_decoded_arrays_keep_objects_apart() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }

  // Check that documents holding booleans and nulls decode into their nodes.
  if (check_decoded_documents_hold_booleans_and_nulls() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
