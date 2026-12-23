#include <math.h>
#include <string.h>
#include "encoder.h"
#include "escape.h"

/**
 * Encodes a JSON string value.
 *
 * @param struct json *json_object
 *   The JSON object to encode.
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 *
 * @return int
 *   Returns 1 when the encoding succeeded; otherwise, 0.
 */
static int encode_string(struct json *json_object, struct string_tokenizer *tokenizer) {
  if (json_object->type != JSON_STRING) {
    return 0;
  }
  // Get the string value.
  char *value = (char *)json_object->value;
  // A string without a value fails to encode, like any other invalid node.
  if (value == NULL) {
    return 0;
  }
  // Append the string value between quotes; json_write_string() returns 0 on
  // success and 1 on failure, the opposite of this function's own return.
  if (json_write_string(tokenizer, value) != 0) {
    return 0;
  }
  // String encoding completed.
  return 1;
}

/**
 * Encodes a JSON number value.
 *
 * @param struct json *json_object
 *   The JSON object to encode.
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 *
 * @return int
 *   Returns 1 when the encoding succeeded; otherwise, 0.
 */
static int encode_number(struct json *json_object, struct string_tokenizer *tokenizer) {
  if (json_object->type != JSON_NUMBER) {
    return 0;
  }
  // Get the number value.
  double *value = (double *)json_object->value;
  // A number without a value fails to encode, like any other invalid node.
  if (value == NULL) {
    return 0;
  }
  // JSON has no NaN or infinity (RFC 8259, section 6): a number holding one
  // fails the encode, instead of writing text json_decode cannot read back.
  if (isfinite(*value) == 0) {
    return 0;
  }
  // Append the double value; libstr returns 0 on success and 1 on failure,
  // the opposite of this function's own return.
  if (st_append_double(tokenizer, value) == 1) {
    return 0;
  }
  // Number encoding completed.
  return 1;
}

/**
 * Encodes a JSON boolean value.
 *
 * @param struct json *json_object
 *   The JSON object to encode.
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 *
 * @return int
 *   Returns 1 when the encoding succeeded; otherwise, 0.
 */
static int encode_boolean(struct json *json_object, struct string_tokenizer *tokenizer) {
  if (json_object->type != JSON_BOOLEAN) {
    return 0;
  }
  // Get the bool value as int.
  int *value = (int *)json_object->value;
  // A boolean without a value fails to encode, like any other invalid node.
  if (value == NULL) {
    return 0;
  }
  // Choose the token: any non-zero value encodes as true, and 0 as false.
  const char *token = "false";
  if (*value != 0) {
    token = "true";
  }
  // Append the token; libstr returns 0 on success and 1 on failure, the
  // opposite of this function's own return.
  if (st_append_string(tokenizer, token) == 1) {
    return 0;
  }
  // Boolean encoding completed.
  return 1;
}

/**
 * Encodes a JSON null value.
 *
 * @param struct json *json_object
 *   The JSON object to encode.
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 *
 * @return int
 *   Returns 1 when the encoding succeeded; otherwise, 0.
 */
static int encode_null(struct json *json_object, struct string_tokenizer *tokenizer) {
  if (json_object->type != JSON_NULL) {
    return 0;
  }
  // Append the null token; libstr returns 0 on success and 1 on failure, the
  // opposite of this function's own return.
  if (st_append_string(tokenizer, "null") == 1) {
    return 0;
  }
  // Null encoding completed.
  return 1;
}

/**
 * Encodes a JSON array value.
 *
 * @param struct json *json_object
 *   The JSON object to encode.
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 * @param size_t level
 *   The number of arrays and objects around the elements, with this array.
 *
 * @return int
 *   Returns 1 when the encoding succeeded; otherwise, 0.
 */
static int encode_array(struct json *json_object, struct string_tokenizer *tokenizer, size_t level) {
  if (json_object->type != JSON_ARRAY) {
    return 0;
  }
  // Append the start array token.
  if (st_append_string(tokenizer, "[") == 1) {
    return 0;
  }
  // Loop through the comma separated array elements; the condition checks
  // each element before the body runs, so an empty array, whose value is
  // NULL, encodes as [].
  struct json *current = json_object->value;
  while (current != NULL) {
    // Append the value.
    if (json_encode_value(current, tokenizer, level) == 0) {
      return 0;
    }
    // Append comma(if there is a next sibling).
    if (current->next != NULL && st_append_string(tokenizer, ",") == 1) {
      return 0;
    }
    // Move forward to the next sibling array.
    current = current->next;
  }
  // Append the end array token.
  if (st_append_string(tokenizer, "]") == 1) {
    return 0;
  }
  // JSON array encoding completed.
  return 1;
}

/**
 * Encodes a JSON object value.
 *
 * @param struct json *json_object
 *   The JSON object to encode.
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 * @param size_t level
 *   The number of arrays and objects around the members, with this object.
 *
 * @return int
 *   Returns 1 when the encoding succeeded; otherwise, 0.
 */
static int encode_object(struct json *json_object, struct string_tokenizer *tokenizer, size_t level) {
  // Ensure the input JSON object is of type JSON_OBJECT.
  if (json_object->type != JSON_OBJECT) {
    return 0;
  }
  // An object node without a key and without a value is an empty object, the
  // form json_empty_object() and an empty decoded object build: write {} and
  // return. Its next link belongs to the chain that holds the object, an
  // array's elements for example, so the loop below must not follow it: it
  // would walk the chain's later nodes, skip them for having no key, and
  // write their commas as the object's members', giving text such as [{,},1].
  if (json_object->key == NULL && json_object->value == NULL) {
    // Append the empty object text.
    if (st_append_string(tokenizer, "{}") == 1) {
      return 0;
    }
    // Empty object encoding completed.
    return 1;
  }
  // Append the start object token '{'.
  if (st_append_string(tokenizer, "{") == 1) {
    return 0;
  }
  // Initialize the pointer to iterate through the JSON object's elements.
  struct json *current = json_object;
  // Move the cursor to the next non-empty key, if the current key is NULL.
  if (current->key == NULL && current->value != NULL) {
    current = current->value;
  }
  // Iterate through each key-value pair in the JSON object.
  do {
    // Every member the loop reaches must have a key and a value: a member
    // without either fails the encode, as the string, number and boolean
    // encoders fail a node without a value, instead of writing invalid text
    // such as {,"b":1} or {"b":1,}, which json_decode cannot read back.
    if (current->key == NULL || current->value == NULL) {
      return 0;
    }
    // Append the key enclosed in quotes.
    if (json_write_string(tokenizer, current->key) != 0) {
      return 0;
    }
    // Append the colon token ':' to separate key and value.
    if (st_append_string(tokenizer, ":") == 1) {
      return 0;
    }
    // Append the encoded value.
    if (json_encode_value(current->value, tokenizer, level) == 0) {
      return 0;
    }
    // Append a comma ',' if there is a next sibling element.
    if (current->next != NULL && st_append_string(tokenizer, ",") == 1) {
      return 0;
    }
    // Move forward to the next sibling object.
    current = current->next;
  } while (current != NULL);
  // Append the end object token '}'.
  if (st_append_string(tokenizer, "}") == 1) {
    return 0;
  }
  // JSON object encoding completed successfully.
  return 1;
}

/** {@inheritdoc} */
int json_encode_value(struct json *json_object, struct string_tokenizer *tokenizer, size_t level) {
  if (json_object == NULL || tokenizer == NULL) {
    return 0;
  }
  // One level more than the limit is refused: json_decode() couldn't read the
  // text again, and the calls inside each other could use up the stack.
  int is_container = (json_object->type == JSON_OBJECT || json_object->type == JSON_ARRAY);
  if (is_container == 1 && level >= JSON_MAX_DEPTH) {
    return 0;
  }
  // Encodes the object based on the different types of JSON values.
  // Check for object token.
  if (json_object->type == JSON_OBJECT) {
    return encode_object(json_object, tokenizer, level + 1);
  }
  // Check for array token.
  if (json_object->type == JSON_ARRAY) {
    return encode_array(json_object, tokenizer, level + 1);
  }
  // Check for string double-quote token.
  if (json_object->type == JSON_STRING) {
    return encode_string(json_object, tokenizer);
  }
  // Check for number token.
  if (json_object->type == JSON_NUMBER) {
    return encode_number(json_object, tokenizer);
  }
  // Check for boolean tokens(true or false).
  if (json_object->type == JSON_BOOLEAN) {
    return encode_boolean(json_object, tokenizer);
  }
  // Check for null token.
  if (json_object->type == JSON_NULL) {
    return encode_null(json_object, tokenizer);
  }
  // Invalid JSON token.
  return 0;
}
