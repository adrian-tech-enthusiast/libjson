#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/json.h"
#include "json_decode_unit_tests.h"

/**
 * Room for the name of a check: its text, and a JSON text or two.
 */
#define NAME_SIZE 512

/**
 * The size of the buffer for a document's escaped text in the name of a check. An
 * enum constant, so the buffers are fixed-size arrays: the build's -Wvla flag
 * refuses variable-length ones.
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
 * Checks that a document is read, and written again as expected.
 *
 * @param const char *document
 *   The document.
 * @param const char *expected
 *   The text that json_encode() has to give for it.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_document_is_kept(const char *document, const char *expected) {
  struct json *decoded = json_decode(document);
  char *encoded = json_encode(decoded);
  json_destroy(decoded);
  const int is_kept = is_expected_text(encoded, expected);
  char escaped_document[ESCAPED_TEXT_BUFFER];
  write_escaped_text(escaped_document, ESCAPED_TEXT_BUFFER, document);
  const char *shown_text = (encoded != NULL) ? encoded : "NULL";
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "'%s' is written again as '%s' ('%s')", escaped_document, expected, shown_text);
  allocator_free(encoded);
  return unit_test_report("json_decode()", is_kept, name);
}

/**
 * Checks that documents are refused.
 *
 * A document that is read fails the check. Its tree is destroyed, so the memory
 * checks see the failure alone, and no leak with it.
 *
 * @param const char *const *documents
 *   The documents.
 * @param const size_t document_count
 *   How many there are.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_documents_are_refused(const char *const *documents, const size_t document_count) {
  int failures = 0;
  for (size_t i = 0; i < document_count; ++i) {
    struct json *decoded = json_decode(documents[i]);
    const int is_refused = (decoded == NULL);
    json_destroy(decoded);
    char escaped_document[ESCAPED_TEXT_BUFFER];
    write_escaped_text(escaped_document, ESCAPED_TEXT_BUFFER, documents[i]);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "'%s' is refused", escaped_document);
    failures += unit_test_report("json_decode()", is_refused, name);
  }
  return failures;
}

/**
 * Checks a node that has to be a string.
 *
 * @param const struct json *node
 *   The node, or NULL.
 * @param const char *place
 *   Where it stands.
 * @param const char *expected_value
 *   The string.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_string_node(const struct json *node, const char *place, const char *expected_value) {
  const char *value = NULL;
  if (node != NULL && node->type == JSON_STRING) {
    value = (const char *)node->value;
  }
  const int is_right = is_expected_text(value, expected_value);
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "%s is the string '%s' ('%s')", place, expected_value, (value != NULL) ? value : "NULL");
  return unit_test_report("json_decode()", is_right, name);
}

/**
 * Checks a node that has to be a number.
 *
 * @param const struct json *node
 *   The node, or NULL.
 * @param const char *place
 *   Where it stands.
 * @param const double expected_value
 *   The number.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_number_node(const struct json *node, const char *place, const double expected_value) {
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "json_decode(): the number of %s", place);
  if (node == NULL || node->type != JSON_NUMBER || node->value == NULL) {
    return unit_test_report(name, 0, "there is one");
  }
  return unit_test_value(name, *(const double *)node->value, expected_value, 0.0);
}

/**
 * Checks a node that has to be a boolean. Its value is one int: 1 for true, 0 for
 * false.
 *
 * @param const struct json *node
 *   The node, or NULL.
 * @param const char *place
 *   Where it stands.
 * @param const int expected_value
 *   The value.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_boolean_node(const struct json *node, const char *place, const int expected_value) {
  int is_right = 0;
  if (node != NULL && node->type == JSON_BOOLEAN && node->value != NULL) {
    is_right = (*(const int *)node->value == expected_value);
  }
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "%s is the boolean %d", place, expected_value);
  return unit_test_report("json_decode()", is_right, name);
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
 *   The number of failed checks.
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

  int failures = 0;
  for (size_t i = 0; i < document_count; ++i) {
    failures += check_document_is_kept(documents[i], documents[i]);
  }
  return failures;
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
 *   The number of failed checks.
 */
static int check_decoded_documents_hold_booleans_and_nulls(void) {
  // The object whose member is the boolean true, stored as the int 1.
  struct json *true_object = json_decode("{\"a\":true}");
  const struct json *true_node = json_find_node(true_object, "a", '.');
  int failures = check_boolean_node(true_node, "the member of {\"a\":true}", 1);
  json_destroy(true_object);

  // The array of null and false, stored as the int 0. Its elements are found by
  // their position; an element has no key.
  struct json *null_false_array = json_decode("[null,false]");
  const struct json *null_element = json_find_node_by_index(null_false_array, 0);
  const struct json *false_element = json_find_node_by_index(null_false_array, 1);
  const int is_null = (null_element != NULL && null_element->type == JSON_NULL);
  failures += unit_test_report("json_decode()", is_null, "the first element of [null,false] is null");
  failures += check_boolean_node(false_element, "the second element of [null,false]", 0);
  json_destroy(null_false_array);
  return failures;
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
 *   The number of failed checks.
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

  return check_documents_are_refused(documents, document_count);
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
 *   The number of failed checks.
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

  int failures = 0;
  for (size_t i = 0; i < array_count; ++i) {
    // The number is the array's only element.
    struct json *decoded = json_decode(array_documents[i]);
    const struct json *number_node = json_find_node_by_index(decoded, 0);
    failures += check_number_node(number_node, array_documents[i], array_values[i]);
    json_destroy(decoded);
  }

  // The object document, whose member "a" holds the number.
  struct json *decoded_object = json_decode("{\"a\":-12.25}");
  const struct json *object_number = json_find_node(decoded_object, "a", '.');
  failures += check_number_node(object_number, "{\"a\":-12.25}", -12.25);
  json_destroy(decoded_object);
  return failures;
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
 *   The number of failed checks.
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

  int failures = 0;
  for (size_t i = 0; i < document_count; ++i) {
    failures += check_document_is_kept(documents[i], documents[i]);
  }
  return failures;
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
 *   The number of failed checks.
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

  return check_documents_are_refused(documents, document_count);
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
 *   The number of failed checks.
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

  return check_documents_are_refused(documents, document_count);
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
 *   The number of failed checks.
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

  return check_documents_are_refused(documents, document_count);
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
 *   The number of failed checks.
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

  int failures = 0;
  for (size_t i = 0; i < document_count; ++i) {
    failures += check_document_is_kept(documents[i], expected_texts[i]);
  }
  return failures;
}

/**
 * Checks what becomes of a name that stands twice in one object.
 *
 * RFC 8259 leaves it open (section 4). Here both members stay in the tree, so they
 * are written again, and a search gives the first one.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_a_name_that_stands_twice(void) {
  const char *document = "{\"a\":1,\"b\":2,\"a\":3}";
  struct json *decoded = json_decode(document);
  const struct json *found = json_find_node(decoded, "a", '.');
  double value = 0.0;
  const int number_status = json_node_to_double(found, &value);
  char *encoded = json_encode(decoded);
  const int is_same_text = is_expected_text(encoded, document);

  int failures = unit_test_report("a name that stands twice", number_status == 0 && value == 1.0, "a search gives the first member");
  failures += unit_test_report("a name that stands twice", is_same_text, "both members are written again");
  allocator_free(encoded);
  json_destroy(decoded);
  return failures;
}

/**
 * Checks the members of an object inside an object.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_members_of_a_nested_object(void) {
  struct json *decoded = json_decode("{\"employee\":{\"name\":\"John\",\"age\":30,\"city\":\"New York\"}}");
  const struct json *name_node = json_find_node(decoded, "employee.name", '.');
  int failures = check_string_node(name_node, "employee.name", "John");
  const struct json *age_node = json_find_node(decoded, "employee.age", '.');
  failures += check_number_node(age_node, "employee.age", 30.0);
  const struct json *city_node = json_find_node(decoded, "employee.city", '.');
  failures += check_string_node(city_node, "employee.city", "New York");
  json_destroy(decoded);
  return failures;
}

/**
 * Copies a damaged copy into a text with a zero byte at its end.
 *
 * A damaged copy comes in a block of exactly its length, with no zero byte
 * behind it, and json_decode() takes a C text. The copy is made with
 * allocator_allocate(), so allocator_free() frees it.
 *
 * @param const char *text
 *   The copy, or NULL when length is 0.
 * @param size_t length
 *   How many bytes the copy has.
 *
 * @return char*
 *   The copy with a `\0` at its end. NULL when the memory is missing.
 */
static char *copy_with_end(const char *text, size_t length) {
  // Room for the bytes and for the zero byte at the end.
  char *copy = allocator_allocate(length + 1, sizeof(char));
  if (copy == NULL) {
    return NULL;
  }
  // The bytes come first; a copy of 0 bytes has no text to take them from.
  if (length > 0 && text != NULL) {
    memcpy(copy, text, length);
  }
  // End the text.
  copy[length] = '\0';
  return copy;
}

/**
 * Tells whether a place lies inside a text or at its end.
 *
 * Lines and bytes in a line count from 1, as json_set_error_in_text()
 * counts them. A line ends at a line feed; the bytes after the last one
 * are a line too. The byte after the last one of a line is a place, so a
 * column one past the line's length passes, and so does the end of the
 * text.
 *
 * @param const char *text
 *   The text the place is counted in.
 * @param size_t length
 *   How many bytes the text has.
 * @param size_t line
 *   The line of the place, from 1.
 * @param size_t column
 *   The byte in the line, from 1.
 *
 * @return int
 *   1 when the place lies inside the text or at its end, otherwise 0.
 */
static int place_is_in_text(const char *text, size_t length, size_t line, size_t column) {
  // A place counts from 1 in both parts.
  if (line < 1 || column < 1) {
    return 0;
  }
  // Walk to the start of the line, counting each line feed as a new line.
  size_t line_start = 0;
  size_t seen_line = 1;
  for (size_t i = 0; i < length; ++i) {
    if (text[i] != '\n') {
      continue;
    }
    seen_line += 1;
    if (seen_line == line) {
      line_start = i + 1;
      break;
    }
  }
  // A line past the last one is no place.
  if (seen_line < line) {
    return 0;
  }
  // Walk to the end of the line: the next line feed, or the end of the text.
  size_t line_end = line_start;
  while (line_end < length && text[line_end] != '\n') {
    line_end += 1;
  }
  // The column may be the byte after the last one of the line.
  const size_t line_length = line_end - line_start;
  return column <= line_length + 1;
}

/**
 * Tells whether a refusal says why, and where, in the text.
 *
 * @param const char *text
 *   The text that was refused.
 * @param size_t length
 *   How many bytes the text has.
 * @param const struct json_error *error
 *   What json_decode_with_error() wrote for the refusal.
 *
 * @return int
 *   1 when the reason is not empty and its place lies inside the text or
 *   at its end, otherwise 0.
 */
static int refusal_is_well_formed(const char *text, size_t length, const struct json_error *error) {
  // A refusal writes a reason, and its place is in the text or at its end.
  if (error->reason[0] == '\0') {
    return 0;
  }
  return place_is_in_text(text, length, error->line, error->column);
}

/**
 * Checks that a decoded tree writes the same text the second time.
 *
 * The tree is written, destroyed, read again and written again. A tree
 * that is read from its own text has to give the same bytes both times:
 * the second writing is the first writing read back.
 *
 * @param struct json *decoded
 *   The tree. It is destroyed, whatever the result.
 *
 * @return int
 *   1 when both writings are the same text, otherwise 0.
 */
static int round_trip_keeps_bytes(struct json *decoded) {
  // Write the tree, then give its memory back.
  char *first = json_encode(decoded);
  json_destroy(decoded);
  if (first == NULL) {
    return 0;
  }
  // Read the text again, as a text that was written has to read.
  struct json *second_decoded = json_decode(first);
  if (second_decoded == NULL) {
    allocator_free(first);
    return 0;
  }
  // Write the second tree, and compare its text with the first one.
  char *second = json_encode(second_decoded);
  json_destroy(second_decoded);
  if (second == NULL) {
    allocator_free(first);
    return 0;
  }
  const int is_same = (strcmp(first, second) == 0);
  allocator_free(first);
  allocator_free(second);
  return is_same;
}

/**
 * Tells whether a letter behind the value makes the reading refuse.
 *
 * A JSON text is one value, with white space around it (RFC 8259,
 * section 2), so a letter behind the value has to refuse the reading.
 * The copy is made with allocator_allocate(), so allocator_free() frees it.
 *
 * @param const char *text
 *   The accepted copy, or NULL when length is 0.
 * @param size_t length
 *   How many bytes the copy has.
 *
 * @return int
 *   1 when the copy with `x` behind it is refused, otherwise 0.
 */
static int trailing_byte_is_refused(const char *text, size_t length) {
  // The copy with one letter behind its value.
  char *with_trailing = allocator_allocate(length + 2, sizeof(char));
  if (with_trailing == NULL) {
    // No room to make the text, so the check cannot pass.
    return 0;
  }
  // The bytes come first; a copy of 0 bytes has no text to take them from.
  if (length > 0 && text != NULL) {
    memcpy(with_trailing, text, length);
  }
  with_trailing[length] = 'x';
  with_trailing[length + 1] = '\0';
  struct json *trailing = json_decode(with_trailing);
  allocator_free(with_trailing);
  json_destroy(trailing);
  return trailing == NULL;
}

/**
 * Takes one damaged copy of a document, and checks what the parser does with it.
 *
 * A copy is taken or refused. A refusal has to say why, and where, in the
 * copy or at its end. A taken copy writes the same text the second time,
 * and a letter behind its value has to refuse the reading.
 *
 * @param const char *text
 *   The damaged copy, in a block of exactly length bytes, with no zero byte
 *   behind it. It may hold zero bytes inside.
 * @param size_t length
 *   How many bytes the copy has.
 * @param void *context
 *   Unused: unit_test_damaged_texts() was given NULL for it.
 *
 * @return int
 *   0 when the copy is taken or refused as it should be, otherwise 1.
 */
static int damaged_document_reader(const char *text, size_t length, void *context) {
  (void)context;
  // The parser takes a C text, so the copy gets a zero byte of its own.
  char *copy = copy_with_end(text, length);
  if (copy == NULL) {
    return 1;
  }
  // Sentinel values no refusal of this short text can hold: a refusal that
  // writes nothing fails on the empty reason and on the place both.
  struct json_error error = {.line = 99, .column = 99, .reason = ""};
  struct json *decoded = json_decode_with_error(copy, &error);
  if (decoded == NULL) {
    // A refusal has to say why, and where, in the copy or at its end.
    const int is_well_formed = refusal_is_well_formed(copy, length, &error);
    allocator_free(copy);
    return (is_well_formed == 1) ? 0 : 1;
  }
  allocator_free(copy);
  // A taken copy writes the same text the second time, and nothing may
  // follow its value.
  if (round_trip_keeps_bytes(decoded) == 0) {
    return 1;
  }
  return (trailing_byte_is_refused(text, length) == 1) ? 0 : 1;
}

/**
 * Checks every damaged copy of a document that has everything in it.
 *
 * The document is one object in an array, with a string that has an
 * escape, a string that has a `\u` escape, a two-byte letter, a number
 * with a fraction and an exponent, true, false, null and an empty object,
 * and an empty array beside the object. Every byte of it gives about ten
 * damaged copies, each in a block of exactly its length, so a read past
 * the end is seen by the memory checks. The reader checks each copy as
 * damaged_document_reader() says.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_damaged_document(void) {
  // The two-byte letter is the hex escapes for its two UTF-8 bytes.
  const char *document = "[{\"a\":\"x\\ny\",\"b\":\"\\u00e9\",\"c\":\"\xC3\xA9\",\"d\":1.25e3,\"e\":true,\"f\":null,\"g\":{},\"h\":false},[]]";
  const size_t length = strlen(document);
  return unit_test_damaged_texts("the parser on every damaged copy of a document", document, length, damaged_document_reader, NULL);
}

/** {@inheritdoc} */
int run_json_decode_unit_tests(void) {
  // Every check runs, also after one that failed.
  int (*const checks[])(void) = {
    check_members_of_a_nested_object,
    check_decoded_arrays_keep_objects_apart,
    check_decoded_documents_hold_booleans_and_nulls,
    check_invalid_numbers_are_rejected,
    check_valid_numbers_keep_their_values,
    check_empty_objects_and_arrays_decode,
    check_malformed_documents_decode_to_null,
    check_text_after_the_value_is_refused,
    check_empty_and_all_whitespace_inputs_are_refused,
    check_whitespace_around_the_value_is_accepted,
    check_a_name_that_stands_twice,
    check_damaged_document
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof(checks) / sizeof(checks[0]); i++) {
    failures += checks[i]();
  }
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
