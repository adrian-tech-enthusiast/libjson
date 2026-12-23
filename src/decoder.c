#include <errno.h>
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <allocator.h>
#include "decoder.h"
#include "escape.h"

/**
 * Decodes the JSON value at the position of the decoder.
 *
 * The position ends on the last character of the value.
 *
 * @param struct json_decoder *decoder
 *   The decoder.
 * @param size_t level
 *   The number of arrays and objects around the value: 0 for the text's own one.
 *
 * @return struct json*
 *   The node of the value; otherwise NULL.
 */
static struct json *decode_value(struct json_decoder *decoder, size_t level);

/**
 * Refuses the text at the position of the decoder.
 *
 * @param struct json_decoder *decoder
 *   The decoder, which gets the reason.
 * @param const char *reason
 *   Why the text is refused.
 *
 * @return struct json*
 *   NULL, for the caller to return.
 */
static struct json *refuse(struct json_decoder *decoder, const char *reason) {
  decoder->reason = reason;
  return NULL;
}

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
  // A part has at least one character, so this step ends on the closing NUL at
  // the latest.
  tokenizer->position++;
  return skip_json_whitespace(tokenizer);
}

/**
 * Decodes a JSON string value.
 *
 * @param struct json_decoder *decoder
 *   The decoder, on the opening quote.
 *
 * @return struct json*
 *   The node of the string; otherwise NULL.
 */
static struct json *decode_string(struct json_decoder *decoder) {
  // Get the characters between the double quotes.
  char *value = json_read_string(decoder->tokenizer, &decoder->reason);
  if (value == NULL) {
    return NULL;
  }
  struct json *json_object = json_create(JSON_STRING, value);
  if (json_object == NULL) {
    allocator_free(value);
  }
  return json_object;
}

/**
 * Moves past the digits at the start of a text.
 *
 * @param const char *text
 *   The text.
 *
 * @return const char*
 *   The first character that is no digit; the text itself when it begins with
 *   none.
 */
static const char *skip_digits(const char *text) {
  const char *rest = text;
  while (*rest >= '0' && *rest <= '9') {
    rest++;
  }
  return rest;
}

/**
 * Moves past the whole part of a number: '0' alone, or a digit from 1 to 9 with
 * any digits after it.
 *
 * @param const char *text
 *   The number after its sign.
 *
 * @return const char*
 *   What follows the whole part, or NULL when there is none. After the '0' of
 *   "01" that is another digit, which begins neither of the other parts.
 */
static const char *skip_whole_part(const char *text) {
  if (*text == '0') {
    return text + 1;
  }
  const char *rest = skip_digits(text);
  return (rest == text) ? NULL : rest;
}

/**
 * Moves past the fraction of a number: a point with one digit or more.
 *
 * @param const char *text
 *   The number after its whole part.
 *
 * @return const char*
 *   What follows the fraction, or the text itself when it begins with no point.
 *   NULL when no digit follows the point.
 */
static const char *skip_fraction(const char *text) {
  if (*text != '.') {
    return text;
  }
  const char *digits = text + 1;
  const char *rest = skip_digits(digits);
  return (rest == digits) ? NULL : rest;
}

/**
 * Moves past the exponent of a number: 'e' or 'E', a sign or none, and one digit
 * or more.
 *
 * @param const char *text
 *   The number after its fraction.
 *
 * @return const char*
 *   What follows the exponent, or the text itself when it begins with neither
 *   letter. NULL when the digits are missing.
 */
static const char *skip_exponent(const char *text) {
  if (*text != 'e' && *text != 'E') {
    return text;
  }
  const char *digits = text + 1;
  if (*digits == '+' || *digits == '-') {
    digits++;
  }
  const char *rest = skip_digits(digits);
  return (rest == digits) ? NULL : rest;
}

/**
 * Checks whether a run of characters is one JSON number.
 *
 * The run must match the JSON number grammar (RFC 8259, section 6): a minus sign
 * or none, the whole part, a fraction or none, and an exponent or none. The
 * whole run must match, so "1.2.3", "-", "01", "+1", "1." and "1e" are no
 * numbers.
 *
 * @param const char *text
 *   The run of characters to check, a NUL-terminated string.
 *
 * @return int
 *   Returns 1 if the whole run is one JSON number, otherwise 0.
 */
static int is_json_number(const char *text) {
  const char *rest = (*text == '-') ? text + 1 : text;
  rest = skip_whole_part(rest);
  if (rest != NULL) {
    rest = skip_fraction(rest);
  }
  if (rest != NULL) {
    rest = skip_exponent(rest);
  }
  return (rest != NULL && *rest == '\0') ? 1 : 0;
}

/**
 * Says whether a number is too large for a double.
 *
 * st_parse_double() refuses such a number, and in some languages it also fails
 * without memory. This tells both apart.
 *
 * @param const char *numbers
 *   The number, one that st_parse_double() refused.
 *
 * @return int
 *   1 when the number is too large for a double, otherwise 0.
 */
static int is_too_large(const char *numbers) {
  // A long double holds more numbers. The ones that it can't hold either give
  // ERANGE.
  errno = 0;
  const long double number = st_stold(numbers);
  return (errno == ERANGE || fabsl(number) > (long double)DBL_MAX) ? 1 : 0;
}

/**
 * Decodes a JSON number value.
 *
 * The number must be valid JSON (RFC 8259, section 6): a run that is not
 * one JSON number, or that overflows a double, fails the decode.
 *
 * @param struct json_decoder *decoder
 *   The decoder, on a minus sign or a digit.
 *
 * @return struct json*
 *   The node of the number; otherwise NULL.
 */
static struct json *decode_number(struct json_decoder *decoder) {
  // Extract the run of numeric characters at the current position.
  const size_t start = decoder->tokenizer->position;
  char *numbers = st_extract_numbers(decoder->tokenizer);
  if (numbers == NULL) {
    return NULL;
  }
  // Convert the run to a double. libstr takes the point as the decimal sign in
  // every language. A number that is too small becomes the nearest double, or 0.
  struct json *json_object = NULL;
  double value = 0.0;
  if (is_json_number(numbers) == 0) {
    decoder->reason = "this is no JSON number";
  } else if (st_parse_double(numbers, &value) == 0) {
    json_object = json_number(value);
  } else if (is_too_large(numbers) == 1) {
    decoder->reason = "the number is too large for a double";
  } else {
    // The memory is missing. The decoder has no reason of its own for that.
  }
  allocator_free(numbers);
  // A refusal belongs to the start of the number.
  if (decoder->reason != NULL) {
    decoder->tokenizer->position = start;
  }
  return json_object;
}

/**
 * Decodes true, false or null (RFC 8259, section 3).
 *
 * @param struct json_decoder *decoder
 *   The decoder, on a character that begins no other value.
 *
 * @return struct json*
 *   The node of the value; otherwise NULL.
 */
static struct json *decode_word(struct json_decoder *decoder) {
  // The position stays when the word isn't there, and moves to the last letter
  // of the one that is.
  if (st_starts_with(decoder->tokenizer, "true") == 1) {
    return json_bool(1);
  }
  if (st_starts_with(decoder->tokenizer, "false") == 1) {
    return json_bool(0);
  }
  if (st_starts_with(decoder->tokenizer, "null") == 1) {
    return json_null();
  }
  return refuse(decoder, JSON_MISSING_VALUE);
}

/**
 * Decodes one element of an array.
 *
 * A decoded object is the chain of its members, linked through next, the same
 * link that the elements of an array use. So the chain goes into one node without
 * a key, the form that json_empty_object() and json_push() build. Only a member
 * has a key.
 *
 * @param struct json_decoder *decoder
 *   The decoder, at the start of the element.
 * @param size_t level
 *   The number of arrays and objects around the element, with its array.
 *
 * @return struct json*
 *   The node of the element; otherwise NULL.
 */
static struct json *decode_array_element(struct json_decoder *decoder, size_t level) {
  struct json *element = decode_value(decoder, level);
  if (element == NULL || element->key == NULL) {
    return element;
  }
  struct json *object = json_create(JSON_OBJECT, element);
  if (object == NULL) {
    json_destroy(element);
  }
  return object;
}

/**
 * Decodes a JSON array value (RFC 8259, section 5).
 *
 * An empty array, [], decodes to the array without elements that
 * json_array() builds. A document that fails to decode frees the elements
 * decoded so far before the NULL return, so no node of the partial array
 * is left to the caller.
 *
 * @param struct json_decoder *decoder
 *   The decoder, on the '[' of the array.
 * @param size_t level
 *   The number of arrays and objects around the elements, with this array.
 *
 * @return struct json*
 *   The node of the array; otherwise NULL.
 */
static struct json *decode_array(struct json_decoder *decoder, size_t level) {
  // Only an array without elements closes here. A ']' after a comma is refused
  // below, where a value is expected.
  char token = next_part(decoder->tokenizer);
  if (token == ']') {
    return json_array();
  }
  // Decode the first element, and then one after each comma.
  struct json *head = decode_array_element(decoder, level);
  struct json *last = head;
  while (last != NULL) {
    token = next_part(decoder->tokenizer);
    if (token != ',') {
      break;
    }
    (void)next_part(decoder->tokenizer);
    struct json *element = decode_array_element(decoder, level);
    if (element != NULL) {
      element->prev = last;
      last->next = element;
    }
    last = element;
  }
  // An element that failed has left its reason, if it wasn't the memory.
  if (last != NULL && token != ']') {
    (void)refuse(decoder, "a comma or ] is expected here");
    last = NULL;
  }
  struct json *array = (last != NULL) ? json_create(JSON_ARRAY, head) : NULL;
  if (array == NULL) {
    json_destroy(head);
  }
  return array;
}

/**
 * Decodes one member of a JSON object: its key, the colon and its value.
 *
 * @param struct json_decoder *decoder
 *   The decoder, at the start of the member.
 * @param size_t level
 *   The number of arrays and objects around the value, with this member's object.
 *
 * @return struct json*
 *   The node of the member, with its key and its value; otherwise NULL.
 */
static struct json *decode_object_member(struct json_decoder *decoder, size_t level) {
  const char quote = st_current_token(decoder->tokenizer);
  if (quote != '"') {
    return refuse(decoder, "a key in double quotes is expected here");
  }
  char *key = json_read_string(decoder->tokenizer, &decoder->reason);
  if (key == NULL) {
    return NULL;
  }
  struct json *value = NULL;
  const char colon = next_part(decoder->tokenizer);
  if (colon == ':') {
    (void)next_part(decoder->tokenizer);
    value = decode_value(decoder, level);
  } else {
    (void)refuse(decoder, "a colon is expected here");
  }
  struct json *member = (value != NULL) ? json_create(JSON_OBJECT, value) : NULL;
  if (member == NULL) {
    json_destroy(value);
    allocator_free(key);
    return NULL;
  }
  member->key = key;
  return member;
}

/**
 * Decodes a JSON object value (RFC 8259, section 4).
 *
 * An empty object, {}, decodes to the object without members that
 * json_empty_object() builds. A document that fails to decode frees the
 * members decoded so far before the NULL return, so no node of the partial
 * object is left to the caller.
 *
 * @param struct json_decoder *decoder
 *   The decoder, on the '{' of the object.
 * @param size_t level
 *   The number of arrays and objects around the members, with this object.
 *
 * @return struct json*
 *   The first member, which leads to the others; otherwise NULL.
 */
static struct json *decode_object(struct json_decoder *decoder, size_t level) {
  // Only an object without members closes here. A '}' after a comma is refused
  // below, where a key is expected.
  char token = next_part(decoder->tokenizer);
  if (token == '}') {
    return json_empty_object();
  }
  // Decode the first member, and then one after each comma.
  struct json *head = decode_object_member(decoder, level);
  struct json *last = head;
  while (last != NULL) {
    token = next_part(decoder->tokenizer);
    if (token != ',') {
      break;
    }
    (void)next_part(decoder->tokenizer);
    struct json *member = decode_object_member(decoder, level);
    if (member != NULL) {
      member->prev = last;
      last->next = member;
    }
    last = member;
  }
  // A member that failed has left its reason, if it wasn't the memory.
  if (last != NULL && token != '}') {
    (void)refuse(decoder, "a comma or } is expected here");
    last = NULL;
  }
  if (last == NULL) {
    json_destroy(head);
    return NULL;
  }
  return head;
}

/** {@inheritdoc} */
static struct json *decode_value(struct json_decoder *decoder, size_t level) {
  const char token = st_current_token(decoder->tokenizer);
  // One level more than the limit is refused, so the calls inside each other
  // can't use up the stack. RFC 8259 allows a limit (section 9).
  if ((token == '{' || token == '[') && level >= JSON_MAX_DEPTH) {
    return refuse(decoder, "arrays and objects lie too deep inside each other");
  }
  // The first character says which type the value has.
  if (token == '{') {
    return decode_object(decoder, level + 1);
  }
  if (token == '[') {
    return decode_array(decoder, level + 1);
  }
  if (token == '"') {
    return decode_string(decoder);
  }
  if (token == '-' || (token >= '0' && token <= '9')) {
    return decode_number(decoder);
  }
  return decode_word(decoder);
}

/** {@inheritdoc} */
struct json *json_decode_text(struct json_decoder *decoder) {
  // Only white space may stand before the value.
  (void)skip_json_whitespace(decoder->tokenizer);
  struct json *json_object = decode_value(decoder, 0);
  if (json_object == NULL) {
    return NULL;
  }
  // And only white space after it: anything else means that the text holds more
  // than the one value, or that it is damaged.
  const char token = next_part(decoder->tokenizer);
  if (token != '\0') {
    json_destroy(json_object);
    return refuse(decoder, "nothing may follow the value");
  }
  return json_object;
}
