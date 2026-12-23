#include <errno.h>
#include <math.h>
#include <stddef.h>
#include "decoder.h"
#include "escape.h"

/**
 * Decodes the JSON value at the position of the tokenizer.
 *
 * The position ends on the last character of the value.
 *
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 * @param size_t level
 *   The number of arrays and objects around the value: 0 for the text's own one.
 *
 * @return struct json*
 *   Returns the decoded JSON object instance; otherwise, NULL.
 */
static struct json *decode_value(struct string_tokenizer *tokenizer, size_t level);

/**
 * Checks whether a character is JSON whitespace.
 *
 * JSON whitespace is space, tab, line feed and carriage return (RFC 8259,
 * section 2), the characters a JSON text may carry around each of its parts.
 *
 * @param const char character
 *   The character to check.
 *
 * @return int
 *   Returns 1 if the character is JSON whitespace, otherwise 0.
 */
static int is_json_whitespace(const char character) {
  if (character == ' ' || character == '\t' || character == '\n' || character == '\r') {
    return 1;
  }
  return 0;
}

/**
 * Moves the tokenizer past a run of JSON whitespace.
 *
 * st_next_token() would skip every other control character too, and JSON allows
 * none of them here.
 *
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer moved past the run of whitespace.
 *
 * @return char
 *   The first character after the run; the closing NUL at the end of the string.
 */
static char skip_json_whitespace(struct string_tokenizer *tokenizer) {
  char token = st_current_token(tokenizer);
  while (is_json_whitespace(token) != 0) {
    tokenizer->position++;
    token = st_current_token(tokenizer);
  }
  return token;
}

/**
 * Moves the tokenizer to the next part of the JSON text.
 *
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer, on the last character of a part.
 *
 * @return char
 *   The first character of the next part; the closing NUL at the end of the
 *   string.
 */
static char next_part(struct string_tokenizer *tokenizer) {
  // The position never goes past the closing NUL.
  if (tokenizer->position < tokenizer->length) {
    tokenizer->position++;
  }
  return skip_json_whitespace(tokenizer);
}

/**
 * Decodes a JSON string value.
 *
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 *
 * @return struct json*
 *   Returns the decoded JSON object instance; otherwise, NULL.
 */
static struct json *decode_string(struct string_tokenizer *tokenizer) {
  // Get the characters between the double quotes.
  char *value = json_read_string(tokenizer);
  if (value == NULL) {
    return NULL;
  }
  // Init the JSON object instance.
  struct json *json_object = json_create(JSON_STRING, value);
  if (json_object == NULL) {
    free(value);
  }
  // String decoding completed.
  return json_object;
}

/**
 * Decodes a JSON boolean value.
 *
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 *
 * @return struct json*
 *   Returns the decoded JSON object instance; otherwise, NULL.
 */
static struct json *decode_boolean(struct string_tokenizer *tokenizer) {
  // Get the current token in the tokenizer.
  const char token = st_current_token(tokenizer);
  // Declare the bool value as int.
  int *value = NULL;
  if (token == 't') {
    // Search for the boolean true token.
    value = st_extract_boolean(tokenizer, "true", 1);
  } else if (token == 'f') {
    // Search for the boolean false token.
    value = st_extract_boolean(tokenizer, "false", 0);
  } else {
    // Invalid JSON boolean token.
    return NULL;
  }
  // Check the extracted value.
  if (value == NULL) {
    return NULL;
  }
  // Init the JSON object instance.
  struct json *json_object = json_create(JSON_BOOLEAN, value);
  if (json_object == NULL) {
    free(value);
  }
  // Boolean decoding completed.
  return json_object;
}

/**
 * Decodes a JSON null value.
 *
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 *
 * @return struct json*
 *   Returns the decoded JSON object instance; otherwise, NULL.
 */
static struct json *decode_null(struct string_tokenizer *tokenizer) {
  // Search for the null string.
  if (st_starts_with(tokenizer, "null") == 0) {
    // Not a null token.
    return NULL;
  }
  // NULL decoding completed.
  return json_create(JSON_NULL, NULL);
}

/**
 * Checks whether a run of characters is one JSON number.
 *
 * The run must match the JSON number grammar (RFC 8259, section 6): an
 * optional '-', then '0' alone or a digit from 1 to 9 followed by any
 * digits, then optionally '.' and one or more digits, then optionally 'e'
 * or 'E', an optional '+' or '-', and one or more digits. The whole run
 * must match: runs that are not JSON numbers, such as "1.2.3", "-", "01",
 * "+1", "1." and "1e", are rejected.
 *
 * @param const char *text
 *   The run of characters to check, a NUL-terminated string.
 *
 * @return int
 *   Returns 1 if the whole run is one JSON number, otherwise 0.
 */
static int is_json_number(const char *text) {
  // Set the index into the run.
  size_t position = 0;
  // Consume the optional minus sign.
  if (text[position] == '-') {
    position++;
  }
  // Read the integer part: '0' alone, or a digit from 1 to 9 followed by
  // any digits. A run whose integer part starts with '0' and carries
  // another digit, such as '01', is not a JSON number, so '0' ends the
  // part on its own.
  const char integer_digit = text[position];
  if (integer_digit == '0') {
    position++;
  } else if (integer_digit >= '1' && integer_digit <= '9') {
    position++;
    while (text[position] >= '0' && text[position] <= '9') {
      position++;
    }
  } else {
    // No integer digit at all, as in '-', '.5' or '+1'.
    return 0;
  }
  // Read the optional fraction: '.' followed by one or more digits.
  if (text[position] == '.') {
    position++;
    if (text[position] < '0' || text[position] > '9') {
      // A '.' with no digit after it, as in '1.'.
      return 0;
    }
    while (text[position] >= '0' && text[position] <= '9') {
      position++;
    }
  }
  // Read the optional exponent: 'e' or 'E', an optional '+' or '-', and
  // one or more digits.
  if (text[position] == 'e' || text[position] == 'E') {
    position++;
    if (text[position] == '+' || text[position] == '-') {
      position++;
    }
    if (text[position] < '0' || text[position] > '9') {
      // An exponent with no digit after it, as in '1e' or '1e+'.
      return 0;
    }
    while (text[position] >= '0' && text[position] <= '9') {
      position++;
    }
  }
  // The whole run must be one number: the scan must reach the NUL. A
  // character left over, as the second point of '1.2.3' or the second
  // digit of '01', rejects the run.
  if (text[position] != '\0') {
    return 0;
  }
  // The run is one JSON number.
  return 1;
}

/**
 * Decodes a JSON number value.
 *
 * The number must be valid JSON (RFC 8259, section 6): a run that is not
 * one JSON number, or that overflows a double, fails the decode.
 *
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 *
 * @return struct json*
 *   Returns the decoded JSON object instance; otherwise, NULL.
 */
static struct json *decode_number(struct string_tokenizer *tokenizer) {
  // Extract the run of numeric characters at the current position.
  char *numbers = st_extract_numbers(tokenizer);
  if (numbers == NULL) {
    return NULL;
  }
  // The run must be one JSON number (RFC 8259, section 6); a run that is
  // not, such as "1.2.3" or "01", is rejected instead of read as a
  // different value.
  if (is_json_number(numbers) == 0) {
    // Not a JSON number: free the run and fail the decode.
    free(numbers);
    return NULL;
  }
  // Convert the run to a double. The check above leaves the run as exactly
  // one JSON number, so strtod() reads the whole run and needs no end
  // pointer. Clear errno first: the call sets it only on a range error, and
  // a stale ERANGE would reject a valid value.
  errno = 0;
  double converted = strtod(numbers, NULL);
  // The number must fit a double: an overflow sets ERANGE and returns
  // HUGE_VAL or -HUGE_VAL. JSON numbers decode to finite doubles, as #44
  // requires on the way out; a value that underflows toward 0 stays
  // accepted, as the conversion returns it.
  if (errno == ERANGE && (converted == HUGE_VAL || converted == -HUGE_VAL)) {
    // An overflow: free the run and fail the decode.
    free(numbers);
    return NULL;
  }
  // Allocate the number's value.
  size_t size = sizeof(double);
  double *value = malloc(size);
  if (value == NULL) {
    // The failed step frees everything allocated so far: the numbers string
    // must not leak on the failure path.
    free(numbers);
    return NULL;
  }
  // Store the converted value.
  *value = converted;
  // Free the memory used for the string numbers.
  free(numbers);
  // Init the JSON object instance.
  struct json *json_object = json_create(JSON_NUMBER, value);
  if (json_object == NULL) {
    free(value);
  }
  // Number decoding completed.
  return json_object;
}

/**
 * Decodes a JSON array value.
 *
 * An empty array, [], decodes to the array without elements that
 * json_array() builds. A document that fails to decode frees the elements
 * decoded so far before the NULL return, so no node of the partial array
 * is left to the caller.
 *
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 * @param size_t level
 *   The number of arrays and objects around the elements, with this array.
 *
 * @return struct json*
 *   Returns the decoded JSON object instance; otherwise, NULL.
 */
static struct json *decode_array(struct string_tokenizer *tokenizer, size_t level) {
  // Get the current token in the tokenizer.
  char token = st_current_token(tokenizer);
  // Check the start of the array.
  if (token != '[') {
    // Not an array.
    return NULL;
  }
  // Loop through the comma separated array elements.
  struct json *head = NULL, *current = NULL, *prev = NULL;
  do {
    // Get the next valid token.
    token = next_part(tokenizer);
    // An empty array closes right after '[': the decode returns the array
    // without elements that json_array() builds. Only the first pass can
    // close here, while head is still NULL and no element is linked yet; a
    // ']' on a later pass closes a list that already holds elements, and
    // the decode fails on it below, as before.
    if (token == ']' && head == NULL) {
      return json_array();
    }
    // Decodes the array value.
    current = decode_value(tokenizer, level);
    if (current == NULL) {
      // The failed step frees everything allocated so far: the elements
      // decoded before this one must not leak on the failure path.
      json_destroy(head);
      return NULL;
    }
    // A decoded object is the chain of its members, linked through next,
    // the same link the array elements use. Wrap the chain in one node
    // without a key, the form json_empty_object() and json_push() build,
    // so the array's chain never touches the members. Only an object
    // member carries a key: json_create sets every node's key to NULL,
    // and only decode_object assigns one.
    if (current->key != NULL) {
      struct json *object_element = json_create(JSON_OBJECT, current);
      if (object_element == NULL) {
        // Free the element just decoded and the elements decoded so far.
        json_destroy(current);
        json_destroy(head);
        return NULL;
      }
      current = object_element;
    }
    // Get the next valid token.
    token = next_part(tokenizer);
    // Updates the position of the current element in the linked list.
    if (head == NULL) {
      head = current;
      prev = current;
    } else {
      prev->next = current;
      current->prev = prev;
      prev = current;
    }
  } while (token == ',');
  // Check the JSON array closing token.
  if (token != ']') {
    json_destroy(head);
    return NULL;
  }
  // Create the array instance.
  struct json *decoded_array = json_create(JSON_ARRAY, head);
  if (decoded_array == NULL) {
    // The failed step frees everything allocated so far: json_destroy frees
    // the elements with their subtrees; freeing the first element alone
    // would leak the elements after it.
    json_destroy(head);
    return NULL;
  }
  // JSON array decoding completed.
  return decoded_array;
}

/**
 * Decodes one member of a JSON object.
 *
 * The member is one key node: the key string between double quotes, the
 * colon, and the value decoded by decode_value(). The helper returns the
 * member node with its key and value set, or NULL when the key, the colon
 * or the value fails to decode; the failed step frees the member's own key
 * and value, and the caller frees the members decoded before this one.
 *
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance, positioned at the start of the member.
 * @param size_t level
 *   The number of arrays and objects around the value, with this member's object.
 *
 * @return struct json*
 *   Returns the decoded member node; otherwise, NULL.
 */
static struct json *decode_object_member(struct string_tokenizer *tokenizer, size_t level) {
  // Extract the object key.
  char *key = json_read_string(tokenizer);
  if (key == NULL) {
    // Not a member key: the caller frees the members decoded before this one.
    return NULL;
  }
  // Check for the colon (:) character.
  char token = next_part(tokenizer);
  if (token != ':') {
    // The failed step frees everything allocated so far: the key of this
    // member must not leak on the failure path.
    free(key);
    return NULL;
  }
  // Get the next valid token.
  (void)next_part(tokenizer);
  // Decodes the object value.
  struct json *value = decode_value(tokenizer, level);
  if (value == NULL) {
    // The failed step frees everything allocated so far: the key of this
    // member must not leak on the failure path.
    free(key);
    return NULL;
  }
  // Create the object instance.
  struct json *member = json_create(JSON_OBJECT, value);
  if (member == NULL) {
    // The failed step frees everything allocated so far: the key of this
    // member and the value just decoded with its subtree must not leak.
    free(key);
    json_destroy(value);
    return NULL;
  }
  // Set the object value and the key.
  member->key = key;
  member->value = value;
  // The member is decoded.
  return member;
}

/**
 * Decodes a JSON object value.
 *
 * An empty object, {}, decodes to the object without members that
 * json_empty_object() builds. A document that fails to decode frees the
 * members decoded so far before the NULL return, so no node of the partial
 * object is left to the caller.
 *
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 * @param size_t level
 *   The number of arrays and objects around the members, with this object.
 *
 * @return struct json*
 *   Returns the decoded JSON object instance; otherwise, NULL.
 */
static struct json *decode_object(struct string_tokenizer *tokenizer, size_t level) {
  // Get the current token in the tokenizer.
  char token = st_current_token(tokenizer);
  // Check the start of the object.
  if (token != '{') {
    // Not an object.
    return NULL;
  }
  // Loop through the comma separated array elements.
  struct json *head = NULL, *prev = NULL;
  do {
    // Move to the next valid token.
    token = next_part(tokenizer);
    // An empty object closes right after '{': the decode returns the object
    // without members that json_empty_object() builds. Only the first pass
    // can close here, while head is still NULL and no member is linked yet;
    // a '}' on a later pass closes a list that already holds members, and
    // the decode fails on it below, as before.
    if (token == '}' && head == NULL) {
      return json_empty_object();
    }
    // Decodes one member: its key node, or NULL when the member fails.
    struct json *current = decode_object_member(tokenizer, level);
    if (current == NULL) {
      // The failed step frees everything allocated so far: the members
      // decoded before this one must not leak on the failure path.
      json_destroy(head);
      return NULL;
    }
    // Get the next valid token.
    token = next_part(tokenizer);
    // Updates the position of the current element in the linked list.
    if (head == NULL) {
      head = current;
      prev = current;
    } else {
      prev->next = current;
      current->prev = prev;
      prev = current;
    }
  } while (token == ',');
  // Check the JSON object closing token.
  if (token != '}') {
    json_destroy(head);
    return NULL;
  }
  // JSON object decoding completed.
  return head;
}

/** {@inheritdoc} */
static struct json *decode_value(struct string_tokenizer *tokenizer, size_t level) {
  // Get the current token in the tokenizer.
  const char token = st_current_token(tokenizer);
  // One level more than the limit is refused, so the calls inside each other
  // can't use up the stack.
  if ((token == '{' || token == '[') && level >= JSON_MAX_DEPTH) {
    return NULL;
  }
  // Decodes the token based on the different types of JSON values.
  // Check for object token.
  if (token == '{') {
    return decode_object(tokenizer, level + 1);
  }
  // Check for array token.
  if (token == '[') {
    return decode_array(tokenizer, level + 1);
  }
  // Check for string double-quote token.
  if (token == '\"') {
    return decode_string(tokenizer);
  }
  // Check for number token: a JSON number starts with '-' or a digit,
  // and the digit test joins with &&, so other tokens fall through.
  if (token == '-' || (token >= '0' && token <= '9')) {
    return decode_number(tokenizer);
  }
  // Check for boolean tokens(true or false).
  if (token == 't' || token == 'f') {
    return decode_boolean(tokenizer);
  }
  // Check for null token.
  if (token == 'n') {
    return decode_null(tokenizer);
  }
  // Invalid JSON token.
  return NULL;
}

/** {@inheritdoc} */
struct json *json_decode_text(struct string_tokenizer *tokenizer) {
  // Only white space may stand before the value.
  (void)skip_json_whitespace(tokenizer);
  struct json *json_object = decode_value(tokenizer, 0);
  if (json_object == NULL) {
    return NULL;
  }
  // And only white space after it: anything else means that the text holds more
  // than the one value, or that it is damaged.
  char token = next_part(tokenizer);
  if (token != '\0') {
    json_destroy(json_object);
    return NULL;
  }
  return json_object;
}
