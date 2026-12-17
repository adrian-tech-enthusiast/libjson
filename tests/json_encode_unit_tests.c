#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/json.h"
#include "json_encode_unit_tests.h"

static int run_json_encode_compare(const char *expected, char *encoded) {
  // Compare the encoded empty JSON string with the expected empty JSON string.
  if (strcmp(encoded, expected) != 0) {
    fprintf(stderr, "Encoded empty JSON value '%s' does not match expected empty JSON value '%s'.\n", encoded, expected);
    return EXIT_FAILURE;
  }
  // Print results.
  printf("Encoded JSON string:  '%s'.\n", encoded);
  printf("Expected JSON string: '%s'.\n", expected);
  printf("--------------------------------------------------------------------------------------\n");
  return EXIT_SUCCESS;
}

/**
 * Build the JSON object {"x": number} for one double value.
 *
 * @param const double number
 *   The value of the object's single member "x".
 *
 * @return struct json *
 *   The JSON object instance, or NULL on failure. The caller owns the
 *   object and destroys it with json_destroy().
 */
static struct json *create_single_number_object(const double number) {
  // Create the empty object that receives the single member.
  struct json *object = json_empty_object();
  if (object == NULL) {
    return NULL;
  }
  // Create the member node that holds the number.
  struct json *member = json_object_number("x", number);
  if (member == NULL) {
    json_destroy(object);
    return NULL;
  }
  // The object takes ownership of the member.
  json_push(object, member);
  // The object is ready.
  return object;
}

static int run_json_encode_unit_tests_a(void) {
  // Create the following JSON object:
  // {
  //   "employee": {
  //     "name": "John",
  //     "age": 30,
  //     "city": "New York"
  //   }
  // }
  struct json *employee = json_object("employee", NULL);
  if (employee == NULL) {
    fprintf(stderr, "Failed to create JSON object.\n");
    return EXIT_FAILURE;
  }

  // Add properties to the employee object.
  json_push(employee, json_object_string("name", "John"));
  json_push(employee, json_object_number("age", 30));
  json_push(employee, json_object_string("city", "New York"));

  // Encode the employee JSON object.
  char expected_json_string[] = "{\"employee\":{\"name\":\"John\",\"age\":30,\"city\":\"New York\"}}";
  char *encoded_json_string = json_encode(employee);
  if (encoded_json_string == NULL) {
    fprintf(stderr, "Failed to encode JSON object.\n");
    json_destroy(employee);
    return EXIT_FAILURE;
  }

  // Compare the encoded JSON string with the expected JSON string.
  int result = run_json_encode_compare(expected_json_string, encoded_json_string);

  // Clean up allocated memory.
  free(encoded_json_string);
  json_destroy(employee);

  return result;
}

static int run_json_encode_unit_tests_b(void) {
  // Create the following JSON object: {}.
  struct json *empty_json = json_empty_object();
  if (empty_json == NULL) {
    fprintf(stderr, "Failed to create empty JSON object.\n");
    return EXIT_FAILURE;
  }

  // Encode the employee JSON object.
  char expected_json_empty_string[] = "{}";
  char *encoded_json_empty_string = json_encode(empty_json);
  if (encoded_json_empty_string == NULL) {
    fprintf(stderr, "Failed to encode JSON object.\n");
    json_destroy(empty_json);
    return EXIT_FAILURE;
  }

  // Compare the encoded empty JSON string with the expected empty JSON string.
  int result = run_json_encode_compare(expected_json_empty_string, encoded_json_empty_string);

  // Clean up allocated memory.
  free(encoded_json_empty_string);
  json_destroy(empty_json);

  return result;
}

static int run_json_encode_unit_tests_c(void) {
  // Create the following JSON object:
  // {
  //   "empty_property": {}
  // }
  struct json *empty_property = json_object("empty_property", NULL);
  if (empty_property == NULL) {
    fprintf(stderr, "Failed to create empty JSON object.\n");
    return EXIT_FAILURE;
  }
  // Add properties to the empty_property object.
  json_push(empty_property, json_empty_object());
  // Encode the employee JSON object.
  char expected[] = "{\"empty_property\":{}}";
  char *encoded = json_encode(empty_property);
  if (encoded == NULL) {
    fprintf(stderr, "Failed to encode JSON object.\n");
    json_destroy(empty_property);
    return EXIT_FAILURE;
  }

  // Compare the encoded empty JSON string with the expected empty JSON string.
  int result = run_json_encode_compare(expected, encoded);

  // Clean up allocated memory.
  free(encoded);
  json_destroy(empty_property);

  return result;
}

static int run_json_encode_unit_tests_d(void) {
  // Create the following JSON object:
  // [
  //   [1,2,3,4],
  //   [5,6,7,8],
  // ]
  struct json *container = json_array();
  if (container == NULL) {
    fprintf(stderr, "Failed to create empty JSON array.\n");
    return EXIT_FAILURE;
  }
  struct json *row_1 = json_array();
  json_push(row_1, json_number(1));
  json_push(row_1, json_number(2));
  json_push(row_1, json_number(3));
  json_push(row_1, json_number(4));

  struct json *row_2 = json_array();
  json_push(row_2, json_number(5));
  json_push(row_2, json_number(6));
  json_push(row_2, json_number(7));
  json_push(row_2, json_number(8));

  // Add properties to the empty_property object.
  json_push(container, row_1);
  json_push(container, row_2);
  // Encode the employee JSON object.
  char expected[] = "[[1,2,3,4],[5,6,7,8]]";
  char *encoded = json_encode(container);
  if (encoded == NULL) {
    fprintf(stderr, "Failed to encode JSON object.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }

  // Compare the encoded JSON string with the expected JSON string.
  int result = run_json_encode_compare(expected, encoded);

  // Clean up allocated memory.
  free(encoded);
  json_destroy(container);

  return result;
}

static int run_json_encode_unit_tests_e(void) {
  // Create the following JSON object:
  // {
  //   "name": "John",
  //   "age": 30,
  //   "city": "New York"
  // }
  struct json *jobject = json_empty_object();
  if (jobject == NULL) {
    fprintf(stderr, "Failed to create JSON object.\n");
    return EXIT_FAILURE;
  }

  // Add properties to the jobject object.
  json_push(jobject, json_object_string("name", "John"));
  json_push(jobject, json_object_number("age", 30));
  json_push(jobject, json_object_string("city", "New York"));

  // Encode the jobject JSON object.
  char expected_json_string[] = "{\"name\":\"John\",\"age\":30,\"city\":\"New York\"}";
  char *encoded_json_string = json_encode(jobject);
  if (encoded_json_string == NULL) {
    fprintf(stderr, "Failed to encode JSON object.\n");
    json_destroy(jobject);
    return EXIT_FAILURE;
  }

  // Compare the encoded JSON string with the expected JSON string.
  int result = run_json_encode_compare(expected_json_string, encoded_json_string);

  // Clean up allocated memory.
  free(encoded_json_string);
  json_destroy(jobject);

  return result;
}

static int run_json_encode_unit_tests_f(void) {
  // Pin the encoded text of non-integer numbers: a number node holding
  // 0.1 encodes as 0.10000000000000001, and 2.5 encodes as 2.5.
  const double numbers[] = {0.1, 2.5};
  const char *expected[] = {
    // One tenth needs 17 significant digits to decode back the same double.
    "{\"x\":0.10000000000000001}",
    // Two and a half is exact in decimal, so it keeps its short form.
    "{\"x\":2.5}",
  };
  // The number of values in the table.
  const size_t count = sizeof(numbers) / sizeof(numbers[0]);

  // Loop through the values.
  for (size_t i = 0; i < count; ++i) {
    // Build the {"x": value} object.
    struct json *object = create_single_number_object(numbers[i]);
    if (object == NULL) {
      fprintf(stderr, "Failed to create the JSON object for '%s'.\n", expected[i]);
      return EXIT_FAILURE;
    }
    // Encode the object.
    char *encoded = json_encode(object);
    if (encoded == NULL) {
      fprintf(stderr, "Failed to encode the JSON object for '%s'.\n", expected[i]);
      json_destroy(object);
      return EXIT_FAILURE;
    }
    // Compare the encoded JSON string with the expected JSON string.
    int result = run_json_encode_compare(expected[i], encoded);
    // Clean up allocated memory.
    free(encoded);
    json_destroy(object);
    if (result == EXIT_FAILURE) {
      return EXIT_FAILURE;
    }
  }
  return EXIT_SUCCESS;
}

/**
 * Encode one value, decode the text back, and compare the decoded double
 * with the original, bit for bit.
 *
 * @param const double value
 *   The original double value.
 * @param const char *name
 *   The value's name, for the result messages.
 *
 * @return int
 *   EXIT_SUCCESS when the round trip gives back the same double, otherwise
 *   EXIT_FAILURE.
 */
static int run_json_encode_round_trip_row(const double value, const char *name) {
  // Build the {"x": value} object.
  struct json *object = create_single_number_object(value);
  if (object == NULL) {
    fprintf(stderr, "Failed to create the JSON object for '%s'.\n", name);
    return EXIT_FAILURE;
  }
  // Encode the object.
  char *encoded = json_encode(object);
  if (encoded == NULL) {
    fprintf(stderr, "Failed to encode the JSON object for '%s'.\n", name);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Decode the encoded text.
  struct json *decoded = json_decode(encoded);
  if (decoded == NULL) {
    fprintf(stderr, "Failed to decode '%s'.\n", encoded);
    free(encoded);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Find the number node of the member "x".
  struct json *node = json_find_node(decoded, "x", '.');
  if (node == NULL || node->value == NULL) {
    fprintf(stderr, "Failed to find 'x' in '%s'.\n", encoded);
    json_destroy(decoded);
    free(encoded);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // The node holds the decoded double; compare it bit for bit.
  double *decoded_value = (double *)node->value;
  if (memcmp(decoded_value, &value, sizeof(double)) != 0) {
    fprintf(stderr, "The decoded value for '%s' is not the same double as the original.\n", name);
    json_destroy(decoded);
    free(encoded);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Print the result.
  printf("Round trip for '%s': encoded '%s', decoded the same double.\n", name, encoded);
  // Clean up allocated memory.
  free(encoded);
  json_destroy(decoded);
  json_destroy(object);
  // The round trip kept the same double.
  return EXIT_SUCCESS;
}

static int run_json_encode_unit_tests_g(void) {
  // Check that decoding the encoded text gives back the same double, bit
  // for bit, for each value of the table.
  const double numbers[] = {0.1, 1.0 / 3.0, 1e-300, -2.5e17, 123456789.123456789};
  const char *names[] = {
    // One tenth: encodes with 17 significant digits.
    "0.1",
    // One third: encodes with 17 significant digits.
    "1.0 / 3.0",
    // A very small value: encodes in exponent form.
    "1e-300",
    // A large negative value: encodes in exponent form with a plus sign.
    "-2.5e17",
    // A long decimal: encodes with 17 significant digits.
    "123456789.123456789",
  };
  // The number of values in the table.
  const size_t count = sizeof(numbers) / sizeof(numbers[0]);

  // Loop through the values.
  for (size_t i = 0; i < count; ++i) {
    // Run the round trip for one value.
    if (run_json_encode_round_trip_row(numbers[i], names[i]) == EXIT_FAILURE) {
      return EXIT_FAILURE;
    }
  }
  return EXIT_SUCCESS;
}

/**
 * {@inheritdoc}
 */
int run_json_encode_unit_tests(void) {
  if (run_json_encode_unit_tests_a() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_unit_tests_b() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_unit_tests_c() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_unit_tests_d() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_unit_tests_e() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_unit_tests_f() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_unit_tests_g() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
