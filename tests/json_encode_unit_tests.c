#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/json.h"
#include "json_encode_unit_tests.h"

/**
 * Room for the name of a check: its text, and a JSON text or two.
 */
#define NAME_SIZE 512

/**
 * Tells whether a text came, and is the expected one.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param const char *expected
 *   The expected text.
 *
 * @return int
 *   1 when they are the same, otherwise 0.
 */
static int is_expected_text(const char *text, const char *expected) {
  return text != NULL && strcmp(text, expected) == 0;
}

/**
 * Checks the text of a tree, and destroys the tree.
 *
 * @param const char *name
 *   What the tree is.
 * @param struct json *tree
 *   The tree, or NULL when it could not be built.
 * @param const int refused_count
 *   How many nodes json_push() refused while the tree was built. Any makes the
 *   check fail.
 * @param const char *expected
 *   The text, or NULL when json_encode() has to refuse the tree.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_text_of_tree(const char *name, struct json *tree, const int refused_count, const char *expected) {
  const int is_built = (tree != NULL && refused_count == 0);
  char *encoded = json_encode(tree);
  json_destroy(tree);
  const int is_right = (expected == NULL) ? (encoded == NULL) : is_expected_text(encoded, expected);
  const char *shown_expected = (expected != NULL) ? expected : "NULL";
  const char *shown_text = (encoded != NULL) ? encoded : "NULL";
  char check_name[NAME_SIZE];
  snprintf(check_name, sizeof(check_name), "%s gives %s (%s)", name, shown_expected, shown_text);
  allocator_free(encoded);
  return unit_test_report("json_encode()", is_built == 1 && is_right == 1, check_name);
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
 *   The number of failed checks.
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

  // Add properties to the employee object.
  struct json *name_member = json_object_string("name", "John");
  int refused_count = json_push(employee, name_member);
  struct json *age_member = json_object_number("age", 30);
  refused_count += json_push(employee, age_member);
  struct json *city_member = json_object_string("city", "New York");
  refused_count += json_push(employee, city_member);
  return check_text_of_tree("an object under a key", employee, refused_count, "{\"employee\":{\"name\":\"John\",\"age\":30,\"city\":\"New York\"}}");
}

/**
 * Encodes an empty object, {}.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_json_encode_empty_object(void) {
  // Create the following JSON object: {}.
  struct json *empty_json = json_empty_object();
  return check_text_of_tree("an empty object", empty_json, 0, "{}");
}

/**
 * Encodes an object whose only member is an empty object.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_json_encode_empty_object_member(void) {
  // Create the following JSON object:
  // {
  //   "empty_property": {}
  // }
  struct json *empty_property = json_object("empty_property", NULL);
  // Add properties to the empty_property object.
  struct json *empty_object = json_empty_object();
  int refused_count = json_push(empty_property, empty_object);
  return check_text_of_tree("a member with an empty object", empty_property, refused_count, "{\"empty_property\":{}}");
}

/**
 * Encodes an array that holds two arrays of numbers.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_json_encode_nested_arrays(void) {
  // Create the following JSON object:
  // [
  //   [1,2,3,4],
  //   [5,6,7,8],
  // ]
  struct json *container = json_array();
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
  return check_text_of_tree("an array of two arrays", container, refused_count, "[[1,2,3,4],[5,6,7,8]]");
}

/**
 * Encodes an object with a string, a number and a second string.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_json_encode_object_members(void) {
  // Create the following JSON object:
  // {
  //   "name": "John",
  //   "age": 30,
  //   "city": "New York"
  // }
  struct json *jobject = json_empty_object();

  // Add properties to the jobject object.
  struct json *name_member = json_object_string("name", "John");
  int refused_count = json_push(jobject, name_member);
  struct json *age_member = json_object_number("age", 30);
  refused_count += json_push(jobject, age_member);
  struct json *city_member = json_object_string("city", "New York");
  refused_count += json_push(jobject, city_member);
  return check_text_of_tree("an object with three members", jobject, refused_count, "{\"name\":\"John\",\"age\":30,\"city\":\"New York\"}");
}

/**
 * Encodes numbers with decimals, and compares their exact text.
 *
 * @return int
 *   The number of failed checks.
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

  int failures = 0;
  for (size_t i = 0; i < count; ++i) {
    struct json *object = create_single_number_object(numbers[i]);
    failures += check_text_of_tree("a number with decimals", object, 0, expected[i]);
  }
  return failures;
}

/**
 * Encode one value, decode the text back, and compare the decoded double
 * with the original, by value and sign.
 *
 * @param const double value
 *   The original double value.
 * @param const char *name
 *   The value's name, for the name of the check.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_json_encode_round_trip_row(const double value, const char *name) {
  // Encode the {"x": value} object, decode its text, and find the number node of
  // the member "x".
  struct json *object = create_single_number_object(value);
  char *encoded = json_encode(object);
  json_destroy(object);
  struct json *decoded = json_decode(encoded);
  const struct json *node = json_find_node(decoded, "x", '.');
  // The node holds the decoded double; compare it by value and sign, not by
  // its bytes, because a double has no unique object representation.
  double decoded_number = 99.0; // No expected value is 99.0, so a missed write shows.
  int is_same = 0;
  if (node != NULL) {
    const int status = json_node_to_double(node, &decoded_number);
    if (status == 0) {
      is_same = unit_test_is_same_number(decoded_number, value);
    }
  }
  json_destroy(decoded);
  char check_name[NAME_SIZE];
  snprintf(check_name, sizeof(check_name), "%s is the same double after its text was read (%s)", name, (encoded != NULL) ? encoded : "NULL");
  allocator_free(encoded);
  return unit_test_report("json_encode()", is_same, check_name);
}

/**
 * Encodes numbers, and decodes the text back to the same double.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_json_encode_number_round_trips(void) {
  // Check that decoding the encoded text gives back the same double, by
  // value and sign, for each value of the table.
  const double numbers[] = {0.1, 1.0 / 3.0, 1e-300, -2.5e17, 123456789.123456789, -0.0};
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
    // Negative zero: encodes with its sign, so the read-back keeps it.
    "-0.0",
  };
  // The number of values in the table.
  const size_t count = sizeof(numbers) / sizeof(numbers[0]);

  int failures = 0;
  for (size_t i = 0; i < count; ++i) {
    failures += run_json_encode_round_trip_row(numbers[i], names[i]);
  }
  return failures;
}

/**
 * Encodes a boolean node without a value, which must fail.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_json_encode_boolean_without_value(void) {
  // Create a boolean node without a value: json_create() takes any value
  // pointer, so json_create(JSON_BOOLEAN, NULL) is a node whose value is
  // missing.
  struct json *boolean = json_create(JSON_BOOLEAN, NULL);
  return check_text_of_tree("a boolean without a value", boolean, 0, NULL);
}

/**
 * Encodes a boolean whose value is 2, which reads as true.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_json_encode_boolean_of_two(void) {
  // Create the following JSON array:
  // [
  //   true
  // ]
  // The boolean's value is 2, neither 0 nor 1: it encodes as true.
  struct json *container = json_array();
  // Create the member node that holds the boolean.
  struct json *boolean = json_bool(2);
  // The container takes ownership of the boolean.
  int refused_count = json_push(container, boolean);
  return check_text_of_tree("a boolean of 2", container, refused_count, "[true]");
}

/**
 * Encodes an empty array, [].
 *
 * @return int
 *   The number of failed checks.
 */
static int run_json_encode_empty_array(void) {
  // Create the following JSON array: [].
  // An array with no elements: its value is NULL.
  struct json *container = json_array();
  return check_text_of_tree("an empty array", container, 0, "[]");
}

/**
 * Encodes an array with true and false.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_json_encode_both_booleans(void) {
  // Create the following JSON array:
  // [
  //   true,
  //   false
  // ]
  // A value of 1 encodes as true and 0 as false: the behaviour the fix keeps.
  struct json *container = json_array();
  // Create the member nodes that hold the two booleans.
  struct json *true_boolean = json_bool(1);
  struct json *false_boolean = json_bool(0);
  // The container takes ownership of the two booleans.
  int refused_count = json_push(container, true_boolean);
  refused_count += json_push(container, false_boolean);
  return check_text_of_tree("both booleans", container, refused_count, "[true,false]");
}

/**
 * Encodes an object whose member is an empty array.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_json_encode_empty_array_member(void) {
  // Create the following JSON object:
  // {
  //   "a": []
  // }
  // The member "a" holds an empty array.
  struct json *object = json_object("a", NULL);
  // Create the member's value: the empty array.
  struct json *empty_array = json_array();
  // The object takes ownership of the empty array.
  int refused_count = json_push(object, empty_array);
  return check_text_of_tree("a member with an empty array", object, refused_count, "{\"a\":[]}");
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
 *   The value's name, for the name of the check.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_json_encode_rejects_non_finite_row(const double value, const char *name) {
  struct json *object = create_single_number_object(value);
  return check_text_of_tree(name, object, 0, NULL);
}

/**
 * Encodes NaN and the two infinities, which must fail.
 *
 * @return int
 *   The number of failed checks.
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

  int failures = 0;
  for (size_t i = 0; i < count; ++i) {
    failures += run_json_encode_rejects_non_finite_row(numbers[i], names[i]);
  }
  return failures;
}

/**
 * Encodes an array with a NaN after a number, which must fail.
 *
 * @return int
 *   The number of failed checks.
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
  // Create the member node that holds the finite number.
  struct json *finite_number = json_number(1);
  // Create the member node that holds the NaN.
  struct json *nan_number = json_number(NAN);
  // The container takes ownership of the two members.
  int refused_count = json_push(container, finite_number);
  refused_count += json_push(container, nan_number);
  return check_text_of_tree("an array with NaN", container, refused_count, NULL);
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
 *   The value's name, for the name of the check.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_json_encode_rejects_valueless_member_row(const enum json_type value_type, const char *name) {
  // Build the member node "w" that receives the value.
  struct json *object = json_object("w", NULL);
  // Create the member's value: a node without a value. json_create() takes
  // any value pointer, so json_create(value_type, NULL) is a node whose
  // value is missing.
  struct json *value = json_create(value_type, NULL);
  // The member takes ownership of the value.
  int refused_count = json_push(object, value);
  return check_text_of_tree(name, object, refused_count, NULL);
}

/**
 * Encodes a string and a number without a value, which must fail.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_json_encode_members_without_value(void) {
  // A string or number node without a value encodes as nothing, and the
  // encode still succeeds: json_encode() returns invalid JSON such as
  // {"w":}, which json_decode cannot read back. The encode must refuse it:
  // an object whose member "w" holds one of the two nodes returns NULL.
  const enum json_type value_types[] = {JSON_NUMBER, JSON_STRING};
  const char *names[] = {
    "a member whose number has no value",
    "a member whose string has no value",
  };
  // The number of types in the table.
  const size_t count = sizeof(value_types) / sizeof(value_types[0]);

  int failures = 0;
  for (size_t i = 0; i < count; ++i) {
    failures += run_json_encode_rejects_valueless_member_row(value_types[i], names[i]);
  }
  return failures;
}

/**
 * Encodes an array whose last element has no value, which must fail.
 *
 * @return int
 *   The number of failed checks.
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
  // Create the member node that holds the finite number.
  struct json *finite_number = json_number(1);
  // Create the member node without a value: json_create() takes any value
  // pointer, so json_create(JSON_NUMBER, NULL) is a node whose value is
  // missing.
  struct json *valueless_number = json_create(JSON_NUMBER, NULL);
  // The container takes ownership of the two members.
  int refused_count = json_push(container, finite_number);
  refused_count += json_push(container, valueless_number);
  return check_text_of_tree("an array whose last element has no value", container, refused_count, NULL);
}

/**
 * Encodes an object whose string and number both hold a value.
 *
 * @return int
 *   The number of failed checks.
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
  // Create the member node that holds the string.
  struct json *string_member = json_object_string("s", "a");
  // Create the member node that holds the number.
  struct json *number_member = json_object_number("n", 1.5);
  // The object takes ownership of the two members.
  int refused_count = json_push(object, string_member);
  refused_count += json_push(object, number_member);
  return check_text_of_tree("a string and a number", object, refused_count, "{\"s\":\"a\",\"n\":1.5}");
}

/**
 * Encodes arrays that hold an empty object before other elements.
 *
 * @return int
 *   The number of failed checks.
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

  int failures = 0;
  for (size_t i = 0; i < document_count; ++i) {
    struct json *decoded = json_decode(documents[i]);
    failures += check_text_of_tree("the tree of the same text", decoded, 0, documents[i]);
  }
  return failures;
}

/**
 * Encodes an array built with an empty object and then a number.
 *
 * @return int
 *   The number of failed checks.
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
  // Create the element node that holds the empty object.
  struct json *empty_object = json_empty_object();
  // Create the element node that holds the number.
  struct json *number = json_number(1);
  // The container takes ownership of the two elements.
  int refused_count = json_push(container, empty_object);
  refused_count += json_push(container, number);
  return check_text_of_tree("an empty object before a number", container, refused_count, "[{},1]");
}

/**
 * Encodes an object whose first member has no value, which must fail.
 *
 * @return int
 *   The number of failed checks.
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
  // Create the member node that has a key but no value.
  struct json *member_without_value = json_object("a", NULL);
  // Create the member node that holds the number.
  struct json *number_member = json_object_number("b", 1);
  // The object takes ownership of the two members.
  int refused_count = json_push(object, member_without_value);
  refused_count += json_push(object, number_member);
  return check_text_of_tree("an object whose first member has no value", object, refused_count, NULL);
}

/**
 * Encodes an object whose last member has no value, which must fail.
 *
 * @return int
 *   The number of failed checks.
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
  // Create the member node that holds the number.
  struct json *number_member = json_object_number("b", 1);
  // Create the member node that has a key but no value.
  struct json *member_without_value = json_object("a", NULL);
  // The object takes ownership of the two members.
  int refused_count = json_push(object, number_member);
  refused_count += json_push(object, member_without_value);
  return check_text_of_tree("an object whose last member has no value", object, refused_count, NULL);
}

/**
 * Encodes an object with a node that has no key, which must fail.
 *
 * @return int
 *   The number of failed checks.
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
  // Create the member node that holds the number.
  struct json *number_member = json_object_number("b", 1);
  // Create the node without a key: json_number() builds a node whose key
  // is NULL.
  struct json *number_without_key = json_number(2);
  // The object takes ownership of the two nodes.
  int refused_count = json_push(object, number_member);
  refused_count += json_push(object, number_without_key);
  return check_text_of_tree("an object with a node that has no key", object, refused_count, NULL);
}

/** {@inheritdoc} */
int run_json_encode_unit_tests(void) {
  // Every check runs, also after one that failed.
  int (*const checks[])(void) = {
    run_json_encode_object_under_a_key,
    run_json_encode_empty_object,
    run_json_encode_empty_object_member,
    run_json_encode_nested_arrays,
    run_json_encode_object_members,
    run_json_encode_non_integer_numbers,
    run_json_encode_number_round_trips,
    run_json_encode_boolean_without_value,
    run_json_encode_boolean_of_two,
    run_json_encode_empty_array,
    run_json_encode_both_booleans,
    run_json_encode_empty_array_member,
    run_json_encode_non_finite_numbers,
    run_json_encode_non_finite_array_element,
    run_json_encode_members_without_value,
    run_json_encode_array_element_without_value,
    run_json_encode_members_with_values,
    run_json_encode_empty_object_round_trips,
    run_json_encode_empty_object_before_number,
    run_json_encode_first_member_without_value,
    run_json_encode_last_member_without_value,
    run_json_encode_member_without_key
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof(checks) / sizeof(checks[0]); i++) {
    failures += checks[i]();
  }
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
