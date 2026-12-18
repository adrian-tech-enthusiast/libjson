#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strutils.h>
#include "../include/json.h"
#include "json_builder_unit_tests.h"

/**
 * Check one json_object_number_string call: the node it builds, the key it
 * holds and the string its value node holds, then free the node.
 *
 * The check passes when the call builds an object node with the key and a
 * string value node holding the number's conversion. The memory checks that
 * run the tests fail the run while the string ldtos allocates inside the
 * builder leaks.
 *
 * @param const char *key
 *   The key every call uses.
 * @param const double number
 *   The number every call converts.
 * @param const char *expected_string
 *   The text ldtos gives for the number; the value node must hold this text.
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
  if (object->type != JSON_object) {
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
  if (value == NULL || value->type != JSON_string || value->value == NULL) {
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
 * Valgrind's Memcheck - fail the run while the string ldtos allocates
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
  // The test compares with ldtos' own output, so it pins the builder's
  // contract without copying the conversion's format from the dependency.
  char *expected_string = ldtos(number);
  if (expected_string == NULL) {
    fprintf(stderr, "Error: ldtos(%g) returned NULL.\n", number);
    return EXIT_FAILURE;
  }
  // Loop through the calls: build, check and free one node per call.
  for (int i = 0; i < call_count; ++i) {
    if (check_json_object_number_string_call(key, number, expected_string) == EXIT_FAILURE) {
      free(expected_string);
      return EXIT_FAILURE;
    }
  }
  // Free the expected string; the test owns it.
  free(expected_string);
  // Print results.
  printf("json_object_number_string built %d nodes with the key '%s'; every node was destroyed.\n", call_count, key);
  return EXIT_SUCCESS;
}

/**
 * {@inheritdoc}
 */
int run_json_builder_unit_tests(void) {
  if (check_json_object_number_string_repeated_calls() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
