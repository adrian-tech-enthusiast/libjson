#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/json.h"
#include "json_destroy_unit_tests.h"

/**
 * The number of nodes in the long sibling chain the destroy check builds.
 * The value comes from issue #34's reproduction: a one-million-element
 * array decoded fine and overflowed the stack when it was destroyed.
 */
static const size_t long_chain_length = 1000000;

/**
 * Check that the destroy functions accept NULL: destroying nothing must
 * return without doing anything.
 *
 * The check also covers the size boundary of json_destroy_multiple: a size
 * of 0 and a negative size over an all-NULL array must return without
 * touching the array.
 *
 * @return int
 *   EXIT_SUCCESS if the calls returned and left the array untouched,
 *   otherwise EXIT_FAILURE.
 */
static int check_destroy_null(void) {
  // Destroying a NULL object must be safe.
  json_destroy(NULL);
  // Destroying a NULL array must be safe too.
  json_destroy_multiple(NULL, 0);
  // The array of the zero and negative sizes: every slot is NULL, and the
  // guard must return without touching it.
  struct json *items[] = {NULL, NULL};
  json_destroy_multiple(items, 0);
  json_destroy_multiple(items, -1);
  if (items[0] != NULL || items[1] != NULL) {
    fprintf(stderr, "Error: json_destroy_multiple touched the array at the zero or negative size.\n");
    return EXIT_FAILURE;
  }
  printf("json_destroy(NULL) and json_destroy_multiple at the NULL and zero or negative sizes returned.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_destroy frees a decoded nested document: an object
 * with a nested object, an array of numbers inside the object, and an
 * array nested in an array at the top level.
 *
 * The check passes when the document decodes, the nested node holds the
 * expected value, and json_destroy completes. The memory checks that run
 * the tests fail the run while any node of the document leaks.
 *
 * @return int
 *   EXIT_SUCCESS if the document decodes and json_destroy completes,
 *   otherwise EXIT_FAILURE.
 */
static int check_destroy_decoded_nested_document(void) {
  // The nested document: an object with a nested object, an array of
  // numbers inside the object, and an array of arrays at the top level.
  char json_string[] = "{\"user\":{\"name\":\"John\",\"age\":30,\"scores\":[1,2]},\"matrix\":[[1,2],[3,4]]}";

  // Decode the document; the decode must succeed.
  struct json *document = json_decode(json_string);
  if (document == NULL) {
    fprintf(stderr, "Failed to decode the nested JSON document.\n");
    return EXIT_FAILURE;
  }

  // Check one nested value, so the check fails if the document did not
  // decode into the nested tree it must destroy. json_find_node returns
  // the value node of the last key, so the node at 'user.name' is the
  // string node itself.
  struct json *name_node = json_find_node(document, "user.name", '.');
  if (name_node == NULL || name_node->type != JSON_STRING || name_node->value == NULL) {
    fprintf(stderr, "The nested node 'user.name' is missing from the decoded document.\n");
    json_destroy(document);
    return EXIT_FAILURE;
  }

  // Check the string value.
  const char *name = (const char *)name_node->value;
  if (strcmp(name, "John") != 0) {
    fprintf(stderr, "The value of 'user.name' is '%s', not 'John'.\n", name);
    json_destroy(document);
    return EXIT_FAILURE;
  }

  // Destroy the document: every node of its subtree must be freed.
  json_destroy(document);
  printf("Destroyed the decoded nested document.\n");
  return EXIT_SUCCESS;
}

/**
 * Build the "user" property of the built nested document: a key node
 * whose children are the "name", "age" and "scores" key nodes.
 *
 * The "scores" key node names an array of the two numbers 1 and 2. The
 * caller pushes the property into the document and owns it.
 *
 * @return struct json*
 *   The "user" key node, or NULL on failure.
 */
static struct json *build_user_property(void) {
  // Add the "user" property: a key node whose children are the "name",
  // "age" and "scores" key nodes.
  struct json *user = json_object("user", NULL);
  if (user == NULL) {
    return NULL;
  }
  struct json *name_member = json_object_string("name", "John");
  int refused_count = json_push(user, name_member);
  struct json *age_member = json_object_number("age", 30);
  refused_count += json_push(user, age_member);
  // The "scores" key node names an array of two numbers.
  struct json *scores = json_object("scores", NULL);
  struct json *scores_array = json_array();
  struct json *number_1 = json_number(1);
  refused_count += json_push(scores_array, number_1);
  struct json *number_2 = json_number(2);
  refused_count += json_push(scores_array, number_2);
  refused_count += json_push(scores, scores_array);
  refused_count += json_push(user, scores);
  if (refused_count != 0) {
    json_destroy(user);
    return NULL;
  }
  // The "user" property is built.
  return user;
}

/**
 * Build the "matrix" property of the built nested document: a key node
 * whose value is an array of two arrays of numbers, [[1, 2], [3, 4]], as
 * the encoder tests build their array of arrays.
 *
 * The caller pushes the property into the document and owns it.
 *
 * @return struct json*
 *   The "matrix" key node, or NULL on failure.
 */
static struct json *build_matrix_property(void) {
  // Add the "matrix" property: a key node whose value is an array of two
  // arrays of numbers, as the encoder tests build their array of arrays.
  struct json *matrix = json_object("matrix", NULL);
  if (matrix == NULL) {
    return NULL;
  }
  struct json *matrix_array = json_array();
  struct json *first_row = json_array();
  struct json *number_1 = json_number(1);
  int refused_count = json_push(first_row, number_1);
  struct json *number_2 = json_number(2);
  refused_count += json_push(first_row, number_2);
  refused_count += json_push(matrix_array, first_row);
  struct json *second_row = json_array();
  struct json *number_3 = json_number(3);
  refused_count += json_push(second_row, number_3);
  struct json *number_4 = json_number(4);
  refused_count += json_push(second_row, number_4);
  refused_count += json_push(matrix_array, second_row);
  refused_count += json_push(matrix, matrix_array);
  if (refused_count != 0) {
    json_destroy(matrix);
    return NULL;
  }
  // The "matrix" property is built.
  return matrix;
}

/**
 * Check that json_destroy frees a builder-built nested document: an
 * object with an object and an array of arrays as properties.
 *
 * The check passes when the document encodes to the expected nested
 * text, which says the document holds the nested tree it must destroy,
 * and json_destroy completes. The memory checks that run the tests fail
 * the run while any node of the document leaks.
 *
 * @return int
 *   EXIT_SUCCESS if the document encodes and json_destroy completes,
 *   otherwise EXIT_FAILURE.
 */
static int check_destroy_built_nested_document(void) {
  // Build the document:
  // {
  //   "user": {
  //     "name": "John",
  //     "age": 30,
  //     "scores": [1, 2]
  //   },
  //   "matrix": [[1, 2], [3, 4]]
  // }
  // As the encoder tests build them, an object's children are key nodes,
  // and a key node's value is the leaf or container node it names.
  struct json *document = json_empty_object();
  if (document == NULL) {
    fprintf(stderr, "Failed to create the JSON object.\n");
    return EXIT_FAILURE;
  }

  // Add the "user" property: a key node whose children are the "name",
  // "age" and "scores" key nodes.
  struct json *user = build_user_property();
  if (user == NULL) {
    fprintf(stderr, "Failed to create the JSON object.\n");
    json_destroy(document);
    return EXIT_FAILURE;
  }
  int refused_count = json_push(document, user);

  // Add the "matrix" property: a key node whose value is an array of two
  // arrays of numbers.
  struct json *matrix = build_matrix_property();
  if (matrix == NULL) {
    fprintf(stderr, "Failed to create the JSON object.\n");
    json_destroy(document);
    return EXIT_FAILURE;
  }
  refused_count += json_push(document, matrix);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(document);
    return EXIT_FAILURE;
  }

  // Check the document encodes to the expected nested text, so the check
  // fails if the document is not the nested tree it must destroy.
  char expected[] = "{\"user\":{\"name\":\"John\",\"age\":30,\"scores\":[1,2]},\"matrix\":[[1,2],[3,4]]}";
  char *encoded = json_encode(document);
  if (encoded == NULL) {
    fprintf(stderr, "Failed to encode the built document.\n");
    json_destroy(document);
    return EXIT_FAILURE;
  }
  if (strcmp(encoded, expected) != 0) {
    fprintf(stderr, "The built document encodes to '%s', not to '%s'.\n", encoded, expected);
    allocator_free(encoded);
    json_destroy(document);
    return EXIT_FAILURE;
  }
  allocator_free(encoded);

  // Destroy the document: every node of its subtree must be freed.
  json_destroy(document);
  printf("Destroyed the builder-built nested document.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_destroy_multiple frees an array of nested documents.
 *
 * The array holds two nested documents and a NULL slot. The check passes
 * when the call completes and clears the array; the memory checks that
 * run the tests fail the run while any node of a document leaks.
 *
 * @return int
 *   EXIT_SUCCESS if the call completes and clears the array, otherwise
 *   EXIT_FAILURE.
 */
static int check_destroy_multiple_nested_documents(void) {
  // Build the first document: {"a":1}.
  struct json *first = json_empty_object();
  if (first == NULL) {
    fprintf(stderr, "Failed to create the JSON object.\n");
    return EXIT_FAILURE;
  }
  struct json *a_member = json_object_number("a", 1);
  int refused_count = json_push(first, a_member);

  // Build the second document: {"b":{"c":"text"}}, an object nested in
  // an object.
  struct json *second = json_empty_object();
  if (second == NULL) {
    fprintf(stderr, "Failed to create the JSON object.\n");
    json_destroy(first);
    return EXIT_FAILURE;
  }
  struct json *b = json_object("b", NULL);
  if (b == NULL) {
    fprintf(stderr, "Failed to create the JSON object.\n");
    json_destroy(second);
    json_destroy(first);
    return EXIT_FAILURE;
  }
  struct json *c_member = json_object_string("c", "text");
  refused_count += json_push(b, c_member);
  refused_count += json_push(second, b);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(second);
    json_destroy(first);
    return EXIT_FAILURE;
  }

  // Destroy the array of documents, with a NULL slot in the middle; the
  // call must free both subtrees and clear the array.
  struct json *items[] = {first, NULL, second};
  json_destroy_multiple(items, 3);
  if (items[0] != NULL || items[1] != NULL || items[2] != NULL) {
    fprintf(stderr, "json_destroy_multiple did not clear the array.\n");
    return EXIT_FAILURE;
  }
  printf("Destroyed two nested documents with json_destroy_multiple.\n");
  return EXIT_SUCCESS;
}

/**
 * Check that json_destroy frees a chain of one million sibling nodes:
 * the children of an array, the shape a decoded array of a million
 * numbers has.
 *
 * The chain is linked through the nodes' next and prev pointers directly,
 * because json_push walks the whole chain on every call, so a million
 * pushes are slow. The check passes when the chain holds the expected
 * number of nodes and json_destroy completes; destroying the chain must
 * not overflow the stack, and the memory checks that run the tests fail
 * the run while any node of the chain leaks.
 *
 * @return int
 *   EXIT_SUCCESS if the chain holds long_chain_length nodes and
 *   json_destroy completes, otherwise EXIT_FAILURE.
 */
static int check_destroy_long_sibling_chain(void) {
  // Build the array: its value is the chain of its elements, as a decoded
  // array holds them.
  struct json *array = json_array();
  if (array == NULL) {
    fprintf(stderr, "Failed to create the JSON array.\n");
    return EXIT_FAILURE;
  }

  // Link one million number nodes into the array's children through next
  // and prev directly, the links json_push and the decoder set.
  struct json *last_child = NULL;
  for (size_t i = 0; i < long_chain_length; ++i) {
    struct json *number = json_number((double)i);
    if (number == NULL) {
      fprintf(stderr, "Failed to create the number nodes of the chain.\n");
      json_destroy(array);
      return EXIT_FAILURE;
    }
    if (last_child == NULL) {
      // The first child becomes the array's value, the chain's head.
      array->value = number;
    } else {
      last_child->next = number;
      number->prev = last_child;
    }
    last_child = number;
  }

  // Count the nodes of the chain, so the check fails when the chain is not
  // the length it must destroy.
  size_t node_count = 0;
  struct json *iterator = (struct json *)array->value;
  while (iterator != NULL) {
    node_count = node_count + 1;
    iterator = iterator->next;
  }
  if (node_count != long_chain_length) {
    fprintf(stderr, "The chain holds %zu nodes, not %zu.\n", node_count, long_chain_length);
    json_destroy(array);
    return EXIT_FAILURE;
  }

  // Destroy the array: freeing the chain must walk the siblings without
  // taking one stack frame per element, and every node must be freed.
  json_destroy(array);
  printf("Destroyed the chain of %zu numbers.\n", long_chain_length);
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_json_destroy_unit_tests(void) {
  if (check_destroy_null() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_destroy_decoded_nested_document() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_destroy_built_nested_document() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_destroy_multiple_nested_documents() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_destroy_long_sibling_chain() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
