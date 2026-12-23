#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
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
 * @return void*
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
 * @param const char *expected_value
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
 * @param double expected_value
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
      allocator_free(encoded);
      json_destroy(decoded);
      return EXIT_FAILURE;
    }

    // Print the result.
    printf("Decoded '%s' and encoded it back unchanged.\n", document);

    // Clean up allocated memory.
    allocator_free(encoded);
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
  if (node->type != JSON_BOOLEAN) {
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
  if (node->type != JSON_NULL) {
    fprintf(stderr, "The node of '%s' is not null.\n", document);
    return EXIT_FAILURE;
  }
  // Print the result.
  printf("The node of '%s' is null.\n", document);
  return EXIT_SUCCESS;
}

/**
 * Helper function to check a decoded JSON number node.
 *
 * This function checks that the given node, decoded from a document, is a
 * number whose value equals the expected one. A number's value is one heap
 * double. The node is checked directly instead of by path, because an array
 * element has no key, and the path helpers of this file report a NULL value
 * as "not found", which cannot describe a node by its type alone.
 *
 * @param struct json *node
 *   The decoded JSON node to check, or NULL when decoding found no node.
 * @param const char *document
 *   The document the node was decoded from, for the failure message.
 * @param double expected_value
 *   The expected number value.
 *
 * @return int
 *   EXIT_SUCCESS if the node is the expected number, otherwise EXIT_FAILURE.
 */
static int check_json_number_node(struct json *node, const char *document, double expected_value) {
  // Check the node was decoded.
  if (node == NULL) {
    fprintf(stderr, "Failed to decode a node of '%s'.\n", document);
    return EXIT_FAILURE;
  }
  // Check the node holds a number.
  if (node->type != JSON_NUMBER) {
    fprintf(stderr, "The node of '%s' is not a number.\n", document);
    return EXIT_FAILURE;
  }
  // Check the node carries a value.
  if (node->value == NULL) {
    fprintf(stderr, "The number node of '%s' carries no value.\n", document);
    return EXIT_FAILURE;
  }
  // Read the node's value; a number's value is one heap double.
  double *decoded_value = (double *)node->value;
  if (*decoded_value != expected_value) {
    fprintf(stderr, "The number of '%s' is %lf, not %lf.\n", document, *decoded_value, expected_value);
    return EXIT_FAILURE;
  }
  // Print the result.
  printf("The number of '%s' is %lf.\n", document, *decoded_value);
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
 * Check that a document whose number is not valid JSON decodes to NULL.
 *
 * json_decode() must reject every number that is not a JSON number (RFC
 * 8259, section 6) instead of reading part of it as a different value:
 * '[-]' is not 0, '[1.2.3]' is not 1.2, '[01]' is not 1, and '1e999'
 * overflows a double, which has no finite value. A document that decodes
 * fails the check, and its tree is destroyed before the failure is
 * reported, so the memory checks that run the tests see the failure alone
 * and no leak with it.
 *
 * @return int
 *   EXIT_SUCCESS if every document decodes to NULL, otherwise EXIT_FAILURE.
 */
static int check_invalid_numbers_are_rejected(void) {
  // Each row is a document whose number is not valid JSON; the decode must
  // return NULL for every document.
  const char *documents[] = {
    // A minus sign with no digit after it.
    "[-]",
    // Two decimal points in one run.
    "[1.2.3]",
    // A minus sign inside the run.
    "[1-2]",
    // A decimal point with no integer digit.
    "[.5]",
    // A leading zero before another digit.
    "[01]",
    // A leading plus sign, which JSON forbids.
    "[+1]",
    // A decimal point with no digit after it.
    "[1.]",
    // A minus sign before a decimal point with no integer digit.
    "[-.5]",
    // An exponent with no digit after it.
    "[1e]",
    // An exponent sign with no digit after it.
    "[1e+]",
    // An exponent without a digit before it, after the minus sign and after the
    // decimal point.
    "[-e5]",
    "[1.e5]",
    // Two exponents.
    "[1ee5]",
    "[1e5e5]",
    // Numbers that overflow a double, on both sides.
    "[1e999]",
    "[-1e999]",
  };
  // The number of documents in the table.
  const size_t document_count = sizeof(documents) / sizeof(documents[0]);

  // Loop through the documents.
  for (size_t i = 0; i < document_count; ++i) {
    const char *document = documents[i];

    // Decode the document; the decode must fail.
    struct json *decoded = json_decode(document);
    if (decoded != NULL) {
      // The document decoded; free the tree it decoded, so the run reports
      // the failure and leaks nothing of its own.
      json_destroy(decoded);
      fprintf(stderr, "Decoded '%s', whose number is not valid JSON.\n", document);
      return EXIT_FAILURE;
    }

    // Print the result.
    printf("'%s' is rejected.\n", document);
  }

  return EXIT_SUCCESS;
}

/**
 * Check that a valid JSON number decodes to the value it decoded to before.
 *
 * The grammar check must not change a valid number: '[0]', '[-0]', '[10]',
 * '[1.5]', '[1e5]', '[2E-3]', '[-0.5e+10]' and '{"a":-12.25}' decode to the
 * same doubles they decoded to before. So do '[5e-324]', the smallest double
 * above 0, and '[1e-999]', which is too small for a double and becomes 0. The
 * number is the array's only
 * element, or the object's member "a". Each decoded document is destroyed at
 * the end of its case, so the memory checks that run the tests fail the run
 * while any node of it leaks.
 *
 * @return int
 *   EXIT_SUCCESS if every valid number keeps its value,
 *   otherwise EXIT_FAILURE.
 */
static int check_valid_numbers_keep_their_values(void) {
  // Each row is a document holding one valid number as its only array
  // element.
  const char *array_documents[] = {
    "[0]",
    "[-0]",
    "[10]",
    "[1.5]",
    "[1e5]",
    "[2E-3]",
    "[-0.5e+10]",
    "[5e-324]",
    "[1e-999]",
  };
  // The value each array document's number must decode to, one per row.
  const double array_values[] = {
    0.0,
    -0.0,
    10.0,
    1.5,
    100000.0,
    0.002,
    -5000000000.0,
    5e-324,
    0.0,
  };
  // The number of rows in the two tables.
  const size_t array_count = sizeof(array_documents) / sizeof(array_documents[0]);

  // Loop through the documents.
  for (size_t i = 0; i < array_count; ++i) {
    const char *document = array_documents[i];

    // Decode the document; the decode must succeed.
    struct json *decoded = json_decode(document);
    if (decoded == NULL) {
      fprintf(stderr, "Failed to decode '%s'.\n", document);
      return EXIT_FAILURE;
    }

    // Find the number: the array's only element, by its position.
    struct json *number_node = json_find_node_by_index(decoded, 0);
    // Check the element is the expected number.
    if (check_json_number_node(number_node, document, array_values[i]) == EXIT_FAILURE) {
      json_destroy(decoded);
      return EXIT_FAILURE;
    }

    // Clean up allocated memory.
    json_destroy(decoded);
  }

  // Decode the object document, whose member "a" holds the number.
  const char *object_document = "{\"a\":-12.25}";
  struct json *decoded_object = json_decode(object_document);
  if (decoded_object == NULL) {
    fprintf(stderr, "Failed to decode '%s'.\n", object_document);
    return EXIT_FAILURE;
  }
  // Find the member's node by its key.
  struct json *object_number = json_find_node(decoded_object, "a", '.');
  // Check the member is the expected number.
  if (check_json_number_node(object_number, object_document, -12.25) == EXIT_FAILURE) {
    json_destroy(decoded_object);
    return EXIT_FAILURE;
  }
  // Clean up allocated memory.
  json_destroy(decoded_object);

  return EXIT_SUCCESS;
}

/**
 * Check that empty objects and arrays decode and encode back unchanged.
 *
 * json_decode() must read every document that holds an empty object or an
 * empty array, alone or as a value: json_encode() already writes {} and [],
 * so the library could not read back its own output. Each document is
 * decoded, encoded back to text and compared with the original; a document
 * that fails to decode, or that does not encode back unchanged, fails the
 * check. Each decoded document is destroyed at the end of its case, so the
 * memory checks that run the tests fail the run while any node of it leaks.
 *
 * @return int
 *   EXIT_SUCCESS if every document decodes and encodes back unchanged,
 *   otherwise EXIT_FAILURE.
 */
static int check_empty_objects_and_arrays_decode(void) {
  // Each row is a document holding an empty object or an empty array,
  // alone or as a value; every document must encode back unchanged, so
  // each row is also its own expected result.
  const char *documents[] = {
    // An empty object on its own.
    "{}",
    // An empty array on its own.
    "[]",
    // An empty array as the value of an object member.
    "{\"a\":[]}",
    // An empty object as the value of an object member.
    "{\"a\":{}}",
    // An empty array and an empty object as the elements of an array.
    "[[],{}]",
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

    // The document must encode back unchanged.
    if (strcmp(encoded, document) != 0) {
      fprintf(stderr, "The decoded '%s' encodes back to '%s'.\n", document, encoded);
      allocator_free(encoded);
      json_destroy(decoded);
      return EXIT_FAILURE;
    }

    // Print the result.
    printf("Decoded '%s' and encoded it back unchanged.\n", document);

    // Clean up allocated memory.
    allocator_free(encoded);
    json_destroy(decoded);
  }

  return EXIT_SUCCESS;
}

/**
 * Check that a malformed document decodes to NULL.
 *
 * json_decode() must reject every malformed document below and return
 * NULL; each row fails at a different point of an object and of an array:
 * a key that is not a string, a value that is not a value, a document
 * that ends early, and a missing closing token. A document that decodes
 * fails the check, and its tree is destroyed before the failure is
 * reported, so the memory checks that run the tests see the failure alone
 * and no leak with it. The memory checks fail the run while any node the
 * decoder decoded before the failure leaks.
 *
 * @return int
 *   EXIT_SUCCESS if every document decodes to NULL, otherwise
 *   EXIT_FAILURE.
 */
static int check_malformed_documents_decode_to_null(void) {
  // Each row is a malformed document; the decode must return NULL for
  // every document. The rows fail at different points, so every error path
  // of the two decoders has a row that reaches it.
  const char *documents[] = {
    // An object whose first key is not a string.
    "{1:2}",
    // An object whose key lacks its first quote.
    "{a\":1}",
    // An object with no colon after the key, and with a comma in its place.
    "{\"a\" 1}",
    "{\"a\",1}",
    // Words that begin like true and false.
    "t",
    "f",
    "[tru]",
    "{\"a\":fals}",
    // An object whose key after the comma is not a string; the first member
    // is already decoded.
    "{\"a\":1,}",
    // An object whose second member has a key with no colon and no value;
    // the first member is already decoded.
    "{\"a\":1,\"b\"}",
    // An object whose second value is not a value; the first member is
    // already decoded.
    "{\"a\":1,\"b\":}",
    // A nested object that fails on the same points: the object's member
    // value is the object that fails.
    "{\"a\":1,\"b\":{\"c\":2,\"d\"}}",
    // An object with no closing brace; the one member is already decoded.
    "{\"a\":1",
    // An array whose first element is not a value.
    "[,]",
    // An array whose element after the comma is not a value; the first two
    // elements are already decoded.
    "[1,2,]",
    // An array the document ends after a comma; the first element is
    // already decoded.
    "[1,",
    // An array whose element after a string is not a value; the string is
    // already decoded.
    "[\"a\",]",
    // An array whose element after a nested array is not a value; the
    // nested array is already decoded.
    "[[1,2],",
    // An array whose element after an object is not a value; the object is
    // already decoded.
    "[{\"a\":1},]",
    // An array with no closing bracket; both elements are already decoded.
    "[1,2",
  };
  // The number of documents in the table.
  const size_t document_count = sizeof(documents) / sizeof(documents[0]);

  // Loop through the documents.
  for (size_t i = 0; i < document_count; ++i) {
    const char *document = documents[i];

    // Decode the document; the decode must fail.
    struct json *decoded = json_decode(document);
    if (decoded != NULL) {
      // The document decoded; free the tree it decoded, so the run reports
      // the failure and leaks nothing of its own.
      json_destroy(decoded);
      fprintf(stderr, "Decoded '%s', which is malformed.\n", document);
      return EXIT_FAILURE;
    }

    // Print the result.
    printf("'%s' is rejected.\n", document);
  }

  return EXIT_SUCCESS;
}

/**
 * The size of the buffer the new checks' messages write a document's
 * escaped text into. An enum constant, so the buffers are fixed-size
 * arrays: the build's -Wvla flag refuses variable-length ones.
 */
enum escaped_text_size {
  /**
   * The documents the checks below name are at most a few characters long,
   * and the escaped text of one character never grows past two, so 64 bytes
   * are far more than any message needs.
   */
  ESCAPED_TEXT_BUFFER = 64
};

/**
 * Writes a document's text into a buffer, with its whitespace escaped.
 *
 * Tab, line feed and carriage return are written as the two characters
 * that print them, so a message that names a document stays on one line of
 * the log; every other character is written as it is. The write stops
 * before the buffer's end, so the text never runs past it.
 *
 * @param char *buffer
 *   The buffer the escaped text is written into.
 * @param const size_t buffer_size
 *   The number of bytes the buffer holds.
 * @param const char *document
 *   The document's text to write.
 */
static void write_escaped_text(char *buffer, const size_t buffer_size, const char *document) {
  // The number of bytes written so far.
  size_t written = 0;
  // Walk the document to its NUL, leaving room for the two characters of an
  // escape pair and for the terminating NUL the buffer ends with.
  for (size_t i = 0; document[i] != '\0' && written + 2 < buffer_size; ++i) {
    if (document[i] == '\t') {
      buffer[written] = '\\';
      buffer[written + 1] = 't';
      written += 2;
    } else if (document[i] == '\n') {
      buffer[written] = '\\';
      buffer[written + 1] = 'n';
      written += 2;
    } else if (document[i] == '\r') {
      buffer[written] = '\\';
      buffer[written + 1] = 'r';
      written += 2;
    } else {
      buffer[written] = document[i];
      written += 1;
    }
  }
  // End the escaped text.
  buffer[written] = '\0';
}

/**
 * Check that text other than whitespace after the top-level value is
 * refused.
 *
 * A JSON text is one value with optional whitespace around it (RFC 8259,
 * section 2): json_decode() must refuse every document below, which holds
 * something other than whitespace after its first complete value, instead
 * of returning a tree that drops the rest of the text. A document that
 * decodes fails the check, and its tree is destroyed before the failure is
 * reported, so the memory checks that run the tests see the failure alone
 * and no leak with it.
 *
 * @return int
 *   EXIT_SUCCESS if every document decodes to NULL, otherwise
 *   EXIT_FAILURE.
 */
static int check_text_after_the_value_is_refused(void) {
  // Each row is a document that holds text after its top-level value; the
  // decode must return NULL for every document.
  const char *documents[] = {
    // A number followed by text.
    "2y08b",
    // A string followed by text.
    "\"ab\" junk",
    // A string followed by the text of another value.
    "\"ab\"\"cd\"",
    // An object followed by text.
    "{}x",
    // An object followed by a closing brace that closes nothing.
    "{\"a\":1}}",
    // An array followed by a comma and another array.
    "[1],[2]",
    // An array followed by whitespace and a closing bracket.
    "[1] ]",
    // A boolean followed by another boolean.
    "true false",
    // Null followed by text.
    "nullx",
  };
  // The number of documents in the table.
  const size_t document_count = sizeof(documents) / sizeof(documents[0]);
  // The document's text with its whitespace escaped, for the messages below,
  // so a message stays on one line of the log.
  char escaped_document[ESCAPED_TEXT_BUFFER];

  // Loop through the documents.
  for (size_t i = 0; i < document_count; ++i) {
    const char *document = documents[i];
    // Write the document's escaped text for the messages below.
    write_escaped_text(escaped_document, ESCAPED_TEXT_BUFFER, document);

    // Decode the document; the decode must fail.
    struct json *decoded = json_decode(document);
    if (decoded != NULL) {
      // The document decoded; free the tree it decoded, so the run reports
      // the failure and leaks nothing of its own.
      json_destroy(decoded);
      fprintf(stderr, "Decoded '%s', which holds text after its value.\n", escaped_document);
      return EXIT_FAILURE;
    }

    // Print the result.
    printf("'%s' is refused.\n", escaped_document);
  }

  return EXIT_SUCCESS;
}

/**
 * Check that an empty input and an all-whitespace input are refused.
 *
 * A JSON text is one value (RFC 8259, section 2): an input that holds no
 * value, empty or whitespace only, must decode to NULL. A document that
 * decodes fails the check, and its tree is destroyed before the failure is
 * reported, so the memory checks that run the tests see the failure alone
 * and no leak with it.
 *
 * @return int
 *   EXIT_SUCCESS if every input decodes to NULL, otherwise EXIT_FAILURE.
 */
static int check_empty_and_all_whitespace_inputs_are_refused(void) {
  // Each row is an input that holds no value; the decode must return NULL
  // for every input.
  const char *documents[] = {
    // The empty input.
    "",
    // Spaces only.
    "   ",
    // Every whitespace character in one input: space, tab, line feed and
    // carriage return (RFC 8259, section 2).
    " \t\n\r",
  };
  // The number of documents in the table.
  const size_t document_count = sizeof(documents) / sizeof(documents[0]);
  // The document's text with its whitespace escaped, for the messages below,
  // so a message stays on one line of the log.
  char escaped_document[ESCAPED_TEXT_BUFFER];

  // Loop through the documents.
  for (size_t i = 0; i < document_count; ++i) {
    const char *document = documents[i];
    // Write the document's escaped text for the messages below.
    write_escaped_text(escaped_document, ESCAPED_TEXT_BUFFER, document);

    // Decode the document; the decode must fail.
    struct json *decoded = json_decode(document);
    if (decoded != NULL) {
      // The document decoded; free the tree it decoded, so the run reports
      // the failure and leaks nothing of its own.
      json_destroy(decoded);
      fprintf(stderr, "Decoded '%s', which holds no value.\n", escaped_document);
      return EXIT_FAILURE;
    }

    // Print the result.
    printf("'%s' is refused.\n", escaped_document);
  }

  return EXIT_SUCCESS;
}

/**
 * Check that whitespace around the top-level value is accepted.
 *
 * A JSON text is one value with optional whitespace around it: space, tab,
 * line feed and carriage return (RFC 8259, section 2). json_decode() must
 * decode every document below, which holds whitespace before or after its
 * value, and the decoded tree must encode back to the document's text
 * without the whitespace: the whitespace changes nothing about the value.
 * Each decoded document is destroyed at the end of its case, so the memory
 * checks that run the tests fail the run while any node of it leaks.
 *
 * @return int
 *   EXIT_SUCCESS if every document decodes and encodes back unchanged,
 *   otherwise EXIT_FAILURE.
 */
static int check_whitespace_around_the_value_is_accepted(void) {
  // Each row is a document with whitespace before or after its value.
  const char *documents[] = {
    // A space before an array.
    " [1]",
    // A tab before an array.
    "\t[1]",
    // A line feed before an object.
    "\n{}",
    // Spaces before a number.
    " 1",
    // A space after an array.
    "[1] ",
    // Spaces around an object.
    "  {}  ",
  };
  // The text each document must encode back to: its own text without the
  // whitespace, one per row.
  const char *expected_texts[] = {
    "[1]",
    "[1]",
    "{}",
    "1",
    "[1]",
    "{}",
  };
  // The number of rows in the two tables.
  const size_t document_count = sizeof(documents) / sizeof(documents[0]);
  // The document's text with its whitespace escaped, for the messages below,
  // so a message stays on one line of the log.
  char escaped_document[ESCAPED_TEXT_BUFFER];

  // Loop through the documents.
  for (size_t i = 0; i < document_count; ++i) {
    const char *document = documents[i];
    // Write the document's escaped text for the messages below.
    write_escaped_text(escaped_document, ESCAPED_TEXT_BUFFER, document);

    // Decode the document; the decode must succeed.
    struct json *decoded = json_decode(document);
    if (decoded == NULL) {
      fprintf(stderr, "Failed to decode '%s'.\n", escaped_document);
      return EXIT_FAILURE;
    }

    // Encode the decoded document back to text.
    char *encoded = json_encode(decoded);
    if (encoded == NULL) {
      fprintf(stderr, "Failed to encode the decoded '%s'.\n", escaped_document);
      json_destroy(decoded);
      return EXIT_FAILURE;
    }

    // The tree must encode back to the document's text without the
    // whitespace.
    if (strcmp(encoded, expected_texts[i]) != 0) {
      fprintf(stderr, "The decoded '%s' encodes back to '%s'; expected '%s'.\n", escaped_document, encoded, expected_texts[i]);
      allocator_free(encoded);
      json_destroy(decoded);
      return EXIT_FAILURE;
    }

    // Print the result.
    printf("Decoded '%s' and encoded it back as '%s'.\n", escaped_document, encoded);

    // Clean up allocated memory.
    allocator_free(encoded);
    json_destroy(decoded);
  }

  return EXIT_SUCCESS;
}

/**
 * Checks what becomes of a name that stands twice in one object.
 *
 * RFC 8259 leaves it open (section 4). Here both members stay in the tree, so they
 * are written again, and a search gives the first one.
 *
 * @return int
 *   EXIT_SUCCESS when the members are as described, otherwise EXIT_FAILURE.
 */
static int check_a_name_that_stands_twice(void) {
  const char *document = "{\"a\":1,\"b\":2,\"a\":3}";
  struct json *decoded = json_decode(document);
  const struct json *found = json_find_node(decoded, "a", '.');
  double value = 0.0;
  const int number_status = json_node_to_double(found, &value);
  char *encoded = json_encode(decoded);
  const int is_same_text = (encoded != NULL && strcmp(encoded, document) == 0);

  int failures = unit_test_report("a name that stands twice", number_status == 0 && value == 1.0, "a search gives the first member");
  failures += unit_test_report("a name that stands twice", is_same_text, "both members are written again");
  allocator_free(encoded);
  json_destroy(decoded);
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/** {@inheritdoc} */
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

  // Check that a document whose number is not valid JSON decodes to NULL.
  if (check_invalid_numbers_are_rejected() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }

  // Check that a valid number decodes to the value it decoded to before.
  if (check_valid_numbers_keep_their_values() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }

  // Check that empty objects and arrays decode and encode back unchanged.
  if (check_empty_objects_and_arrays_decode() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }

  // Check that a malformed document decodes to NULL.
  if (check_malformed_documents_decode_to_null() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }

  // Check that text other than whitespace after the top-level value is
  // refused.
  if (check_text_after_the_value_is_refused() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }

  // Check that an empty input and an all-whitespace input are refused.
  if (check_empty_and_all_whitespace_inputs_are_refused() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }

  // Check that whitespace around the top-level value is accepted.
  if (check_whitespace_around_the_value_is_accepted() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }

  // Check that an object keeps both members with the same name.
  return check_a_name_that_stands_twice();
}
