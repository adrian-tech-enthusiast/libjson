#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/json.h"
#include "json_encode_unit_tests.h"

/**
 * Compares an encoded text with the expected one, and prints both.
 *
 * @param const char *expected
 *   The expected JSON text.
 * @param char *encoded
 *   The encoded JSON text.
 *
 * @return int
 *   EXIT_SUCCESS if the texts are the same, otherwise EXIT_FAILURE.
 */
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
 * @return struct json*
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
  int refused_count = json_push(object, member);
  if (refused_count != 0) {
    json_destroy(object);
    return NULL;
  }
  // The object is ready.
  return object;
}

/**
 * Encodes an object stored under a key, with its three members.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_object_under_a_key(void) {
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
  struct json *name_member = json_object_string("name", "John");
  int refused_count = json_push(employee, name_member);
  struct json *age_member = json_object_number("age", 30);
  refused_count += json_push(employee, age_member);
  struct json *city_member = json_object_string("city", "New York");
  refused_count += json_push(employee, city_member);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(employee);
    return EXIT_FAILURE;
  }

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
  allocator_free(encoded_json_string);
  json_destroy(employee);

  return result;
}

/**
 * Encodes an empty object, {}.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_empty_object(void) {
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
  allocator_free(encoded_json_empty_string);
  json_destroy(empty_json);

  return result;
}

/**
 * Encodes an object whose only member is an empty object.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_empty_object_member(void) {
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
  struct json *empty_object = json_empty_object();
  int refused_count = json_push(empty_property, empty_object);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(empty_property);
    return EXIT_FAILURE;
  }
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
  allocator_free(encoded);
  json_destroy(empty_property);

  return result;
}

/**
 * Encodes an array that holds two arrays of numbers.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_nested_arrays(void) {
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
  struct json *number_1 = json_number(1);
  int refused_count = json_push(row_1, number_1);
  struct json *number_2 = json_number(2);
  refused_count += json_push(row_1, number_2);
  struct json *number_3 = json_number(3);
  refused_count += json_push(row_1, number_3);
  struct json *number_4 = json_number(4);
  refused_count += json_push(row_1, number_4);

  struct json *row_2 = json_array();
  struct json *number_5 = json_number(5);
  refused_count += json_push(row_2, number_5);
  struct json *number_6 = json_number(6);
  refused_count += json_push(row_2, number_6);
  struct json *number_7 = json_number(7);
  refused_count += json_push(row_2, number_7);
  struct json *number_8 = json_number(8);
  refused_count += json_push(row_2, number_8);

  // Add properties to the empty_property object.
  refused_count += json_push(container, row_1);
  refused_count += json_push(container, row_2);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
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
  allocator_free(encoded);
  json_destroy(container);

  return result;
}

/**
 * Encodes an object with a string, a number and a second string.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_object_members(void) {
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
  struct json *name_member = json_object_string("name", "John");
  int refused_count = json_push(jobject, name_member);
  struct json *age_member = json_object_number("age", 30);
  refused_count += json_push(jobject, age_member);
  struct json *city_member = json_object_string("city", "New York");
  refused_count += json_push(jobject, city_member);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(jobject);
    return EXIT_FAILURE;
  }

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
  allocator_free(encoded_json_string);
  json_destroy(jobject);

  return result;
}

/**
 * Encodes numbers with decimals, and compares their exact text.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_non_integer_numbers(void) {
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
    allocator_free(encoded);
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
    allocator_free(encoded);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Find the number node of the member "x".
  struct json *node = json_find_node(decoded, "x", '.');
  if (node == NULL || node->value == NULL) {
    fprintf(stderr, "Failed to find 'x' in '%s'.\n", encoded);
    json_destroy(decoded);
    allocator_free(encoded);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // The node holds the decoded double; compare it bit for bit.
  double *decoded_value = (double *)node->value;
  if (memcmp(decoded_value, &value, sizeof(double)) != 0) {
    fprintf(stderr, "The decoded value for '%s' is not the same double as the original.\n", name);
    json_destroy(decoded);
    allocator_free(encoded);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Print the result.
  printf("Round trip for '%s': encoded '%s', decoded the same double.\n", name, encoded);
  // Clean up allocated memory.
  allocator_free(encoded);
  json_destroy(decoded);
  json_destroy(object);
  // The round trip kept the same double.
  return EXIT_SUCCESS;
}

/**
 * Encodes numbers, and decodes the text back to the same double.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_number_round_trips(void) {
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
 * Encodes a boolean node without a value, which must fail.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_boolean_without_value(void) {
  // Create a boolean node without a value: json_create() takes any value
  // pointer, so json_create(JSON_BOOLEAN, NULL) is a node whose value is
  // missing.
  struct json *boolean = json_create(JSON_BOOLEAN, NULL);
  if (boolean == NULL) {
    fprintf(stderr, "Failed to create the JSON boolean.\n");
    return EXIT_FAILURE;
  }
  // Encode it: the encoder reads the value pointer, which is NULL here, so
  // the encoding must fail and return NULL instead of crashing.
  char *encoded = json_encode(boolean);
  if (encoded != NULL) {
    fprintf(stderr, "Encoding a boolean without a value returned '%s'; expected NULL.\n", encoded);
    allocator_free(encoded);
    json_destroy(boolean);
    return EXIT_FAILURE;
  }
  // Clean up allocated memory.
  json_destroy(boolean);
  return EXIT_SUCCESS;
}

/**
 * Encodes a boolean whose value is 2, which reads as true.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_boolean_of_two(void) {
  // Create the following JSON array:
  // [
  //   true
  // ]
  // The boolean's value is 2, neither 0 nor 1: it encodes as true.
  struct json *container = json_array();
  if (container == NULL) {
    fprintf(stderr, "Failed to create the JSON array.\n");
    return EXIT_FAILURE;
  }
  // Create the member node that holds the boolean.
  struct json *boolean = json_bool(2);
  if (boolean == NULL) {
    fprintf(stderr, "Failed to create the JSON boolean.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // The container takes ownership of the boolean.
  int refused_count = json_push(container, boolean);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // Encode the array.
  char expected[] = "[true]";
  char *encoded = json_encode(container);
  if (encoded == NULL) {
    fprintf(stderr, "Failed to encode the JSON array.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // Compare the encoded JSON string with the expected JSON string.
  int result = run_json_encode_compare(expected, encoded);
  // Clean up allocated memory.
  allocator_free(encoded);
  json_destroy(container);
  return result;
}

/**
 * Encodes an empty array, [].
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_empty_array(void) {
  // Create the following JSON array: [].
  // An array with no elements: its value is NULL.
  struct json *container = json_array();
  if (container == NULL) {
    fprintf(stderr, "Failed to create the JSON array.\n");
    return EXIT_FAILURE;
  }
  // Encode the array.
  char expected[] = "[]";
  char *encoded = json_encode(container);
  if (encoded == NULL) {
    fprintf(stderr, "Failed to encode the empty JSON array.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // Compare the encoded JSON string with the expected JSON string.
  int result = run_json_encode_compare(expected, encoded);
  // Clean up allocated memory.
  allocator_free(encoded);
  json_destroy(container);
  return result;
}

/**
 * Encodes an array with true and false.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_both_booleans(void) {
  // Create the following JSON array:
  // [
  //   true,
  //   false
  // ]
  // A value of 1 encodes as true and 0 as false: the behaviour the fix keeps.
  struct json *container = json_array();
  if (container == NULL) {
    fprintf(stderr, "Failed to create the JSON array.\n");
    return EXIT_FAILURE;
  }
  // Create the member nodes that hold the two booleans.
  struct json *true_boolean = json_bool(1);
  if (true_boolean == NULL) {
    fprintf(stderr, "Failed to create the true JSON boolean.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  struct json *false_boolean = json_bool(0);
  if (false_boolean == NULL) {
    fprintf(stderr, "Failed to create the false JSON boolean.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // The container takes ownership of the two booleans.
  int refused_count = json_push(container, true_boolean);
  refused_count += json_push(container, false_boolean);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // Encode the array.
  char expected[] = "[true,false]";
  char *encoded = json_encode(container);
  if (encoded == NULL) {
    fprintf(stderr, "Failed to encode the JSON array.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // Compare the encoded JSON string with the expected JSON string.
  int result = run_json_encode_compare(expected, encoded);
  // Clean up allocated memory.
  allocator_free(encoded);
  json_destroy(container);
  return result;
}

/**
 * Encodes an object whose member is an empty array.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_empty_array_member(void) {
  // Create the following JSON object:
  // {
  //   "a": []
  // }
  // The member "a" holds an empty array.
  struct json *object = json_object("a", NULL);
  if (object == NULL) {
    fprintf(stderr, "Failed to create the JSON object.\n");
    return EXIT_FAILURE;
  }
  // Create the member's value: the empty array.
  struct json *empty_array = json_array();
  if (empty_array == NULL) {
    fprintf(stderr, "Failed to create the empty JSON array.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // The object takes ownership of the empty array.
  int refused_count = json_push(object, empty_array);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Encode the object.
  char expected[] = "{\"a\":[]}";
  char *encoded = json_encode(object);
  if (encoded == NULL) {
    fprintf(stderr, "Failed to encode the JSON object.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Compare the encoded JSON string with the expected JSON string.
  int result = run_json_encode_compare(expected, encoded);
  // Clean up allocated memory.
  allocator_free(encoded);
  json_destroy(object);
  return result;
}

/**
 * Encode one value and check that the encode refuses it.
 *
 * The value is NaN or an infinity: JSON has no NaN or infinity
 * (RFC 8259, section 6), so the encode must fail and return NULL,
 * instead of writing text json_decode cannot read back.
 *
 * @param const double value
 *   The value of the object's single member "x".
 * @param const char *name
 *   The value's name, for the result messages.
 *
 * @return int
 *   EXIT_SUCCESS when json_encode() returned NULL, otherwise
 *   EXIT_FAILURE.
 */
static int run_json_encode_rejects_non_finite_row(const double value, const char *name) {
  // Build the {"x": value} object.
  struct json *object = create_single_number_object(value);
  if (object == NULL) {
    fprintf(stderr, "Failed to create the JSON object for '%s'.\n", name);
    return EXIT_FAILURE;
  }
  // Encode the object: the value is not finite, so the encode must fail.
  char *encoded = json_encode(object);
  if (encoded != NULL) {
    fprintf(stderr, "Encoding the '%s' member returned '%s'; expected NULL.\n", name, encoded);
    allocator_free(encoded);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Clean up allocated memory.
  json_destroy(object);
  // The encode refused the value.
  return EXIT_SUCCESS;
}

/**
 * Encodes NaN and the two infinities, which must fail.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_non_finite_numbers(void) {
  // JSON has no NaN or infinity (RFC 8259, section 6): an object holding one
  // fails to encode, instead of writing the bare words nan, inf and -inf that
  // json_decode cannot read back.
  const double numbers[] = {NAN, INFINITY, -INFINITY};
  const char *names[] = {
    // Not a number.
    "NAN",
    // Positive infinity.
    "INFINITY",
    // Negative infinity.
    "-INFINITY",
  };
  // The number of values in the table.
  const size_t count = sizeof(numbers) / sizeof(numbers[0]);

  // Loop through the values.
  for (size_t i = 0; i < count; ++i) {
    // Run the check for one value.
    if (run_json_encode_rejects_non_finite_row(numbers[i], names[i]) == EXIT_FAILURE) {
      return EXIT_FAILURE;
    }
  }
  return EXIT_SUCCESS;
}

/**
 * Encodes an array with a NaN after a number, which must fail.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_non_finite_array_element(void) {
  // Create the following JSON array:
  // [
  //   1,
  //   NaN
  // ]
  // The finite number encodes, but the NaN member fails the whole encode:
  // the array must return NULL, not partial text.
  struct json *container = json_array();
  if (container == NULL) {
    fprintf(stderr, "Failed to create the JSON array.\n");
    return EXIT_FAILURE;
  }
  // Create the member node that holds the finite number.
  struct json *finite_number = json_number(1);
  if (finite_number == NULL) {
    fprintf(stderr, "Failed to create the finite JSON number.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // Create the member node that holds the NaN.
  struct json *nan_number = json_number(NAN);
  if (nan_number == NULL) {
    fprintf(stderr, "Failed to create the NaN JSON number.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // The container takes ownership of the two members.
  int refused_count = json_push(container, finite_number);
  refused_count += json_push(container, nan_number);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // Encode the array: the NaN member must fail the encode.
  char *encoded = json_encode(container);
  if (encoded != NULL) {
    fprintf(stderr, "Encoding the array with a NaN member returned '%s'; expected NULL.\n", encoded);
    allocator_free(encoded);
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // Clean up allocated memory.
  json_destroy(container);
  return EXIT_SUCCESS;
}

/**
 * Build an object whose member "w" holds a node without a value, and check
 * that the encode refuses it.
 *
 * A string or number node whose value is NULL must fail the encode, as a
 * boolean without a value does (#23), instead of encoding as nothing and
 * leaving invalid JSON such as {"w":}, which json_decode cannot read back.
 *
 * @param const enum json_type value_type
 *   The type of the member's value node: JSON_NUMBER or JSON_STRING.
 * @param const char *name
 *   The value's name, for the result messages.
 *
 * @return int
 *   EXIT_SUCCESS when json_encode() returned NULL, otherwise
 *   EXIT_FAILURE.
 */
static int run_json_encode_rejects_valueless_member_row(const enum json_type value_type, const char *name) {
  // Build the member node "w" that receives the value.
  struct json *object = json_object("w", NULL);
  if (object == NULL) {
    fprintf(stderr, "Failed to create the JSON object for '%s'.\n", name);
    return EXIT_FAILURE;
  }
  // Create the member's value: a node without a value. json_create() takes
  // any value pointer, so json_create(value_type, NULL) is a node whose
  // value is missing.
  struct json *value = json_create(value_type, NULL);
  if (value == NULL) {
    fprintf(stderr, "Failed to create the JSON value for '%s'.\n", name);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // The member takes ownership of the value.
  int refused_count = json_push(object, value);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Encode the object: the member's value has none, so the encode must fail.
  char *encoded = json_encode(object);
  if (encoded != NULL) {
    fprintf(stderr, "Encoding the object with the '%s' member returned '%s'; expected NULL.\n", name, encoded);
    allocator_free(encoded);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Clean up allocated memory.
  json_destroy(object);
  // The encode refused the member without a value.
  return EXIT_SUCCESS;
}

/**
 * Encodes a string and a number without a value, which must fail.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_members_without_value(void) {
  // A string or number node without a value encodes as nothing, and the
  // encode still succeeds: json_encode() returns invalid JSON such as
  // {"w":}, which json_decode cannot read back. The encode must refuse it:
  // an object whose member "w" holds one of the two nodes returns NULL.
  const enum json_type value_types[] = {JSON_NUMBER, JSON_STRING};
  const char *names[] = {
    // A number node without a value.
    "number",
    // A string node without a value.
    "string",
  };
  // The number of types in the table.
  const size_t count = sizeof(value_types) / sizeof(value_types[0]);

  // Loop through the types.
  for (size_t i = 0; i < count; ++i) {
    // Run the check for one type.
    if (run_json_encode_rejects_valueless_member_row(value_types[i], names[i]) == EXIT_FAILURE) {
      return EXIT_FAILURE;
    }
  }
  return EXIT_SUCCESS;
}

/**
 * Encodes an array whose last element has no value, which must fail.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_array_element_without_value(void) {
  // Create the following JSON array:
  // [
  //   1,
  //   <a number node without a value>
  // ]
  // The finite number encodes, but the member without a value fails the
  // whole encode: the array must return NULL, not partial text such as
  // [1,], which json_decode cannot read back.
  struct json *container = json_array();
  if (container == NULL) {
    fprintf(stderr, "Failed to create the JSON array.\n");
    return EXIT_FAILURE;
  }
  // Create the member node that holds the finite number.
  struct json *finite_number = json_number(1);
  if (finite_number == NULL) {
    fprintf(stderr, "Failed to create the finite JSON number.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // Create the member node without a value: json_create() takes any value
  // pointer, so json_create(JSON_NUMBER, NULL) is a node whose value is
  // missing.
  struct json *valueless_number = json_create(JSON_NUMBER, NULL);
  if (valueless_number == NULL) {
    fprintf(stderr, "Failed to create the JSON number without a value.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // The container takes ownership of the two members.
  int refused_count = json_push(container, finite_number);
  refused_count += json_push(container, valueless_number);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // Encode the array: the member without a value must fail the encode.
  char *encoded = json_encode(container);
  if (encoded != NULL) {
    fprintf(stderr, "Encoding the array with a member without a value returned '%s'; expected NULL.\n", encoded);
    allocator_free(encoded);
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // Clean up allocated memory.
  json_destroy(container);
  return EXIT_SUCCESS;
}

/**
 * Encodes an object whose string and number both hold a value.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_members_with_values(void) {
  // Create the following JSON object:
  // {
  //   "s": "a",
  //   "n": 1.5
  // }
  // A string and a number that hold values: the encode must keep writing
  // them, exactly as before.
  struct json *object = json_empty_object();
  if (object == NULL) {
    fprintf(stderr, "Failed to create the JSON object.\n");
    return EXIT_FAILURE;
  }
  // Create the member node that holds the string.
  struct json *string_member = json_object_string("s", "a");
  if (string_member == NULL) {
    fprintf(stderr, "Failed to create the JSON string member.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Create the member node that holds the number.
  struct json *number_member = json_object_number("n", 1.5);
  if (number_member == NULL) {
    fprintf(stderr, "Failed to create the JSON number member.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // The object takes ownership of the two members.
  int refused_count = json_push(object, string_member);
  refused_count += json_push(object, number_member);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Encode the object.
  char expected[] = "{\"s\":\"a\",\"n\":1.5}";
  char *encoded = json_encode(object);
  if (encoded == NULL) {
    fprintf(stderr, "Failed to encode the JSON object.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Compare the encoded JSON string with the expected JSON string.
  int result = run_json_encode_compare(expected, encoded);
  // Clean up allocated memory.
  allocator_free(encoded);
  json_destroy(object);
  return result;
}

/**
 * Encodes arrays that hold an empty object before other elements.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_empty_object_round_trips(void) {
  // Check that an empty object before a sibling encodes correctly: each
  // document below holds an empty object as an element of an array, which
  // the decode reads since #25; decoding the document and encoding it back
  // must give the same text. The empty object is a node without a key and
  // without a value, and its next link belongs to the array, so the encode
  // must write {} for it and stop, not walk the array's later elements and
  // write their commas as the object's members'.
  const char *documents[] = {
    // An empty object, then a number.
    "[{},1]",
    // Two empty objects.
    "[{},{}]",
    // An empty object, then a string, then a number.
    "[{},\"x\",3]",
    // An empty object as an element of the array a member holds.
    "{\"a\":[{},1]}",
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
 * Encodes an array built with an empty object and then a number.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_empty_object_before_number(void) {
  // Create the following JSON array:
  // [
  //   {},
  //   1
  // ]
  // Built with the builders: json_array(), then json_push() of the empty
  // object and of the number. The empty object node's next link belongs to
  // the array, so the encode must write {} for it and stop, not walk the
  // array's elements and write their commas as the object's members'.
  struct json *container = json_array();
  if (container == NULL) {
    fprintf(stderr, "Failed to create the JSON array.\n");
    return EXIT_FAILURE;
  }
  // Create the element node that holds the empty object.
  struct json *empty_object = json_empty_object();
  if (empty_object == NULL) {
    fprintf(stderr, "Failed to create the empty JSON object.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // Create the element node that holds the number.
  struct json *number = json_number(1);
  if (number == NULL) {
    fprintf(stderr, "Failed to create the JSON number.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // The container takes ownership of the two elements.
  int refused_count = json_push(container, empty_object);
  refused_count += json_push(container, number);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // Encode the array.
  char expected[] = "[{},1]";
  char *encoded = json_encode(container);
  if (encoded == NULL) {
    fprintf(stderr, "Failed to encode the JSON array.\n");
    json_destroy(container);
    return EXIT_FAILURE;
  }
  // Compare the encoded JSON string with the expected JSON string.
  int result = run_json_encode_compare(expected, encoded);
  // Clean up allocated memory.
  allocator_free(encoded);
  json_destroy(container);
  return result;
}

/**
 * Encodes an object whose first member has no value, which must fail.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_first_member_without_value(void) {
  // Create the following JSON object:
  // {
  //   "a": <no value>,
  //   "b": 1
  // }
  // The member "a" has a key but no value, and it is the object's first
  // member: the encode must fail on it and return NULL, instead of writing
  // the invalid text {,"b":1}, which json_decode cannot read back.
  struct json *object = json_empty_object();
  if (object == NULL) {
    fprintf(stderr, "Failed to create the JSON object.\n");
    return EXIT_FAILURE;
  }
  // Create the member node that has a key but no value.
  struct json *member_without_value = json_object("a", NULL);
  if (member_without_value == NULL) {
    fprintf(stderr, "Failed to create the JSON member without a value.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Create the member node that holds the number.
  struct json *number_member = json_object_number("b", 1);
  if (number_member == NULL) {
    fprintf(stderr, "Failed to create the JSON number member.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // The object takes ownership of the two members.
  int refused_count = json_push(object, member_without_value);
  refused_count += json_push(object, number_member);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Encode the object: the member without a value must fail the encode.
  char *encoded = json_encode(object);
  if (encoded != NULL) {
    fprintf(stderr, "Encoding the object with the member without a value first returned '%s'; expected NULL.\n", encoded);
    allocator_free(encoded);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Clean up allocated memory.
  json_destroy(object);
  return EXIT_SUCCESS;
}

/**
 * Encodes an object whose last member has no value, which must fail.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_last_member_without_value(void) {
  // Create the following JSON object:
  // {
  //   "b": 1,
  //   "a": <no value>
  // }
  // The member "a" has a key but no value, and it is the object's last
  // member: the encode must fail on it and return NULL, instead of writing
  // the invalid text {"b":1,}, which json_decode cannot read back.
  struct json *object = json_empty_object();
  if (object == NULL) {
    fprintf(stderr, "Failed to create the JSON object.\n");
    return EXIT_FAILURE;
  }
  // Create the member node that holds the number.
  struct json *number_member = json_object_number("b", 1);
  if (number_member == NULL) {
    fprintf(stderr, "Failed to create the JSON number member.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Create the member node that has a key but no value.
  struct json *member_without_value = json_object("a", NULL);
  if (member_without_value == NULL) {
    fprintf(stderr, "Failed to create the JSON member without a value.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // The object takes ownership of the two members.
  int refused_count = json_push(object, number_member);
  refused_count += json_push(object, member_without_value);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Encode the object: the member without a value must fail the encode.
  char *encoded = json_encode(object);
  if (encoded != NULL) {
    fprintf(stderr, "Encoding the object with the member without a value last returned '%s'; expected NULL.\n", encoded);
    allocator_free(encoded);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Clean up allocated memory.
  json_destroy(object);
  return EXIT_SUCCESS;
}

/**
 * Encodes an object with a node that has no key, which must fail.
 *
 * @return int
 *   EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_member_without_key(void) {
  // Create the following JSON object:
  // {
  //   "b": 1,
  //   <a number node without a key>
  // }
  // The number node has a value but no key: pushed into an object, it is
  // not a member, and the encode must fail on it and return NULL, instead
  // of writing the invalid text {"b":1,}, which json_decode cannot read back.
  struct json *object = json_empty_object();
  if (object == NULL) {
    fprintf(stderr, "Failed to create the JSON object.\n");
    return EXIT_FAILURE;
  }
  // Create the member node that holds the number.
  struct json *number_member = json_object_number("b", 1);
  if (number_member == NULL) {
    fprintf(stderr, "Failed to create the JSON number member.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Create the node without a key: json_number() builds a node whose key
  // is NULL.
  struct json *number_without_key = json_number(2);
  if (number_without_key == NULL) {
    fprintf(stderr, "Failed to create the JSON number without a key.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // The object takes ownership of the two nodes.
  int refused_count = json_push(object, number_member);
  refused_count += json_push(object, number_without_key);
  if (refused_count != 0) {
    fprintf(stderr, "Failed to add a node to its container.\n");
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Encode the object: the node without a key must fail the encode.
  char *encoded = json_encode(object);
  if (encoded != NULL) {
    fprintf(stderr, "Encoding the object with the member without a key returned '%s'; expected NULL.\n", encoded);
    allocator_free(encoded);
    json_destroy(object);
    return EXIT_FAILURE;
  }
  // Clean up allocated memory.
  json_destroy(object);
  return EXIT_SUCCESS;
}

/**
 * Runs the encode checks of the built documents: a nested object, an empty
 * object, an object with an empty object property, an array of arrays, and
 * a flat object.
 *
 * @return int
 *   EXIT_SUCCESS if every check of the group passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_built_document_checks(void) {
  if (run_json_encode_object_under_a_key() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_empty_object() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_empty_object_member() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_nested_arrays() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_object_members() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

/**
 * Runs the encode checks of the number tables: the pinned text of two
 * non-integer numbers, and the encode/decode round trip of five doubles.
 *
 * @return int
 *   EXIT_SUCCESS if every check of the group passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_number_checks(void) {
  if (run_json_encode_non_integer_numbers() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_number_round_trips() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

/**
 * Runs the encode checks of the booleans and the empty containers: a
 * boolean without a value, the booleans true and false, the empty array,
 * and the empty array as a member's value.
 *
 * @return int
 *   EXIT_SUCCESS if every check of the group passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_boolean_and_container_checks(void) {
  if (run_json_encode_boolean_without_value() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_boolean_of_two() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_empty_array() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_both_booleans() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_empty_array_member() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

/**
 * Runs the encode checks of the non-finite numbers: NaN and the two
 * infinities fail the encode on their own and as members of an array.
 *
 * @return int
 *   EXIT_SUCCESS if every check of the group passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_non_finite_checks(void) {
  if (run_json_encode_non_finite_numbers() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_non_finite_array_element() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

/**
 * Runs the encode checks of the members without a value: a string or
 * number node without a value as a member, and the same node as an element
 * of an array.
 *
 * @return int
 *   EXIT_SUCCESS if every check of the group passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_valueless_member_checks(void) {
  if (run_json_encode_members_without_value() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_array_element_without_value() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

/**
 * Runs the encode check of the members that hold values: a string and a
 * number with their values keep encoding exactly as before.
 *
 * @return int
 *   EXIT_SUCCESS if the check of the group passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_value_holding_member_checks(void) {
  if (run_json_encode_members_with_values() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

/**
 * Runs the encode checks of the empty object before a sibling: the decoded
 * documents that hold one, and the same array built with the builders.
 *
 * @return int
 *   EXIT_SUCCESS if every check of the group passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_empty_object_before_sibling_checks(void) {
  if (run_json_encode_empty_object_round_trips() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_empty_object_before_number() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

/**
 * Runs the encode checks of the members without a value or a key: the
 * member without a value first and last in the object, and the node without
 * a key.
 *
 * @return int
 *   EXIT_SUCCESS if every check of the group passes, otherwise EXIT_FAILURE.
 */
static int run_json_encode_valueless_or_keyless_member_checks(void) {
  if (run_json_encode_first_member_without_value() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_last_member_without_value() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_member_without_key() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_json_encode_unit_tests(void) {
  if (run_json_encode_built_document_checks() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_number_checks() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_boolean_and_container_checks() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_non_finite_checks() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_valueless_member_checks() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_value_holding_member_checks() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_empty_object_before_sibling_checks() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (run_json_encode_valueless_or_keyless_member_checks() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
