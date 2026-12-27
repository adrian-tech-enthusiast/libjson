/**
 * @file decoder.c
 * @brief Read the values of a JSON text, from the outer one to the inner ones.
 */

#include <errno.h>
#include <float.h>
#include <math.h>
#include <stddef.h>
#include <allocator.h>
#include "decoder.h"
#include "escape.h"
#include "node.h"

/**
 * What an array and an object do differently, while their children are decoded.
 */
struct list_form {

  /**
   * Decodes one child, an element or a member, at the position of the decoder.
   *
   * @var struct json *(*decode_child)(struct json_decoder *decoder, size_t level).
   */
  struct json *(*decode_child)(struct json_decoder *decoder, size_t level);

  /**
   * The character behind the last child.
   *
   * @var char closing_character.
   */
  char closing_character;

  /**
   * The reason when neither a comma nor the closing character follows a child.
   *
   * @var const char *missing_comma.
   */
  const char *missing_comma;
};

/**
 * The children that were decoded so far, linked through next and prev.
 */
struct node_list {

  /**
   * The first one, or NULL when there is none yet.
   *
   * @var struct json *first.
   */
  struct json *first;

  /**
   * The last one, or NULL when there is none yet.
   *
   * @var struct json *last.
   */
  struct json *last;
};

/**
 * Decode the JSON value at the position of the decoder.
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
 * Refuse the text at the position of the decoder.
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
 * Tell whether a character is white space of JSON.
 *
 * It is a space, a tab, a line feed or a carriage return (RFC 8259, section 2).
 *
 * @param char character
 *   The character.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int is_white_space(char character) {
  return character == ' ' || character == '\t' || character == '\n' || character == '\r';
}

/**
 * Move past the white space at the position.
 *
 * st_next_token() would skip every other control character too, and JSON allows none of
 * them here.
 *
 * @param struct string_tokenizer *tokenizer
 *   The text with its position.
 *
 * @return char
 *   The first other character; the closing NUL at the end of the text.
 */
static char skip_white_space(struct string_tokenizer *tokenizer) {
  char character = st_current_token(tokenizer);
  while (is_white_space(character)) {
    tokenizer->position++;
    character = st_current_token(tokenizer);
  }
  return character;
}

/**
 * Move to the next part of the text.
 *
 * @param struct string_tokenizer *tokenizer
 *   The text, with its position on the last character of a part.
 *
 * @return char
 *   The first character of the next part; the closing NUL at the end of the text.
 */
static char next_part(struct string_tokenizer *tokenizer) {
  // A part has at least one character, so this step ends on the closing NUL at the latest.
  tokenizer->position++;
  return skip_white_space(tokenizer);
}

/**
 * Decode a string.
 *
 * @param struct json_decoder *decoder
 *   The decoder, on the opening quote.
 *
 * @return struct json*
 *   The node of the string; otherwise NULL.
 */
static struct json *decode_string(struct json_decoder *decoder) {
  char *value = json_read_string(decoder->tokenizer, &decoder->reason);
  return json_create_with_value(JSON_STRING, value);
}

/**
 * Tell whether a character is a decimal digit.
 *
 * @param char character
 *   The character.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int is_digit(char character) {
  return character >= '0' && character <= '9';
}

/**
 * Move past the digits at the start of a text.
 *
 * @param const char *text
 *   The text.
 *
 * @return const char*
 *   The first character that is no digit; the text itself when it begins with none.
 */
static const char *skip_digits(const char *text) {
  const char *rest = text;
  while (is_digit(*rest)) {
    rest++;
  }
  return rest;
}

/**
 * Move past the whole part of a number: '0' alone, or a digit from 1 to 9 with any digits
 * behind it.
 *
 * @param const char *text
 *   The number behind its sign.
 *
 * @return const char*
 *   What follows the whole part, or NULL when there is none. Behind the '0' of "01" that is
 *   another digit, which begins neither of the other parts.
 */
static const char *skip_whole_part(const char *text) {
  if (*text == '0') {
    return text + 1;
  }

  const char *rest = skip_digits(text);
  return (rest == text) ? NULL : rest;
}

/**
 * Move past the fraction of a number: a point with one digit or more.
 *
 * @param const char *text
 *   The number behind its whole part.
 *
 * @return const char*
 *   What follows the fraction, or the text itself when it begins with no point. NULL when no
 *   digit follows the point.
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
 * Move past the exponent of a number: 'e' or 'E', a sign or none, and one digit or more.
 *
 * @param const char *text
 *   The number behind its fraction.
 *
 * @return const char*
 *   What follows the exponent, or the text itself when it begins with neither letter. NULL
 *   when the digits are missing.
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
 * Tell whether a whole text is one JSON number.
 *
 * It is a minus sign or none, the whole part, a fraction or none, and an exponent or none
 * (RFC 8259, section 6). So "1.2.3", "-", "01", "+1", "1." and "1e" are no numbers.
 *
 * @param const char *text
 *   The text.
 *
 * @return int
 *   1 when it is; otherwise 0.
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
  return rest != NULL && *rest == '\0';
}

/**
 * Tell whether a number is too large for a double.
 *
 * st_parse_double() refuses such a number, and in some languages it also fails without
 * memory. This tells both apart.
 *
 * @param const char *number
 *   The number, one that st_parse_double() refused.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int is_too_large(const char *number) {
  // A long double holds more numbers. The ones that it can't hold either give ERANGE.
  errno = 0;
  long double value = st_stold(number);
  return errno == ERANGE || fabsl(value) > (long double)DBL_MAX;
}

/**
 * Create the node of a number from its text.
 *
 * libstr takes the point as the decimal sign in every language. A number that is too small
 * becomes the nearest double, or 0.
 *
 * @param struct json_decoder *decoder
 *   The decoder, which gets the reason of a refusal.
 * @param const char *text
 *   The text of the number, or of what stands in its place.
 *
 * @return struct json*
 *   The node of the number; otherwise NULL.
 */
static struct json *convert_number(struct json_decoder *decoder, const char *text) {
  if (!is_json_number(text)) {
    return refuse(decoder, "this is no JSON number");
  }

  double value = 0.0;
  if (st_parse_double(text, &value) == 0) {
    return json_number(value);
  }
  if (is_too_large(text)) {
    return refuse(decoder, "the number is too large for a double");
  }
  // The memory is missing. That has no reason of its own, see struct json_decoder.
  return NULL;
}

/**
 * Decode a number.
 *
 * @param struct json_decoder *decoder
 *   The decoder, on a minus sign or a digit. After a refusal, the position is there again.
 *
 * @return struct json*
 *   The node of the number; otherwise NULL.
 */
static struct json *decode_number(struct json_decoder *decoder) {
  size_t start = decoder->tokenizer->position;
  char *text = st_extract_numbers(decoder->tokenizer);
  if (text == NULL) {
    return NULL;
  }

  struct json *node = convert_number(decoder, text);
  allocator_free(text);
  if (node == NULL) {
    decoder->tokenizer->position = start;
  }
  return node;
}

/**
 * Decode true, false or null (RFC 8259, section 3).
 *
 * @param struct json_decoder *decoder
 *   The decoder, on a character that begins no other value.
 *
 * @return struct json*
 *   The node of the value; otherwise NULL.
 */
static struct json *decode_word(struct json_decoder *decoder) {
  // The position stays when the word isn't there, and moves to the last letter of the one
  // that is.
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
 * Append a node to a list.
 *
 * @param struct node_list *list
 *   The list.
 * @param struct json *node
 *   The node.
 */
static void append_node(struct node_list *list, struct json *node) {
  if (list->first == NULL) {
    list->first = node;
  } else {
    list->last->next = node;
    node->prev = list->last;
  }
  list->last = node;
}

/**
 * Move past a comma, when there is one.
 *
 * @param struct string_tokenizer *tokenizer
 *   The text, with its position on what follows a child.
 *
 * @return int
 *   1 when there was a comma, and the position is on the next part. Otherwise 0.
 */
static int skip_comma(struct string_tokenizer *tokenizer) {
  if (st_current_token(tokenizer) != ',') {
    return 0;
  }

  (void)next_part(tokenizer); // The next child looks at its first character itself.
  return 1;
}

/**
 * Decode all children of an array or an object, up to its closing character.
 *
 * @param struct json_decoder *decoder
 *   The decoder, at the start of the first child.
 * @param const struct list_form *form
 *   What a child looks like, and what stands behind the last one.
 * @param size_t level
 *   The number of arrays and objects around the children.
 *
 * @return struct json*
 *   The first child, which leads to the others. NULL when one of them is refused; the ones
 *   before it are freed then.
 */
static struct json *decode_children(struct json_decoder *decoder, const struct list_form *form, size_t level) {
  struct node_list children = {.first = NULL, .last = NULL};
  int goes_on = 1;
  while (goes_on != 0) {
    struct json *child = form->decode_child(decoder, level);
    if (child == NULL) {
      json_destroy(children.first);
      return NULL;
    }
    append_node(&children, child);
    (void)next_part(decoder->tokenizer); // skip_comma() looks at it.
    goes_on = skip_comma(decoder->tokenizer);
  }

  if (st_current_token(decoder->tokenizer) != form->closing_character) {
    json_destroy(children.first);
    return refuse(decoder, form->missing_comma);
  }
  return children.first;
}

/**
 * Decode one element of an array.
 *
 * A decoded object is the chain of its members, linked through next, the same link that the
 * elements of an array use. So the chain goes into one node without a key, the form that
 * json_empty_object() and json_push() build. Only a member has a key.
 *
 * @param struct json_decoder *decoder
 *   The decoder, at the start of the element.
 * @param size_t level
 *   The number of arrays and objects around the element, with its array.
 *
 * @return struct json*
 *   The node of the element; otherwise NULL.
 */
static struct json *decode_element(struct json_decoder *decoder, size_t level) {
  struct json *element = decode_value(decoder, level);
  if (element == NULL || element->key == NULL) {
    return element;
  }
  return json_create_around(JSON_OBJECT, element);
}

/**
 * Decode the colon and the value of a member.
 *
 * @param struct json_decoder *decoder
 *   The decoder, on the closing quote of the key.
 * @param size_t level
 *   The number of arrays and objects around the value, with the member's object.
 *
 * @return struct json*
 *   The member without its key; otherwise NULL.
 */
static struct json *decode_member_value(struct json_decoder *decoder, size_t level) {
  char colon = next_part(decoder->tokenizer);
  if (colon != ':') {
    return refuse(decoder, "a colon is expected here");
  }

  (void)next_part(decoder->tokenizer); // The value looks at its first character itself.
  struct json *value = decode_value(decoder, level);
  return json_create_around(JSON_OBJECT, value);
}

/**
 * Decode one member of an object: its key, a colon and its value.
 *
 * @param struct json_decoder *decoder
 *   The decoder, at the start of the member.
 * @param size_t level
 *   The number of arrays and objects around the value, with the member's object.
 *
 * @return struct json*
 *   The node of the member; otherwise NULL.
 */
static struct json *decode_member(struct json_decoder *decoder, size_t level) {
  char quote = st_current_token(decoder->tokenizer);
  if (quote != '"') {
    return refuse(decoder, "a key in double quotes is expected here");
  }

  char *key = json_read_string(decoder->tokenizer, &decoder->reason);
  if (key == NULL) {
    return NULL;
  }
  struct json *member = decode_member_value(decoder, level);
  if (member == NULL) {
    allocator_free(key);
    return NULL;
  }
  member->key = key;
  return member;
}

/**
 * Decode an array (RFC 8259, section 5).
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
  static const struct list_form array_form = {.decode_child = decode_element, .closing_character = ']', .missing_comma = "a comma or ] is expected here"};

  // Only an array without elements closes here. A ']' behind a comma is no value.
  char first_character = next_part(decoder->tokenizer);
  if (first_character == ']') {
    return json_array();
  }

  struct json *first_element = decode_children(decoder, &array_form, level);
  return json_create_around(JSON_ARRAY, first_element);
}

/**
 * Decode an object (RFC 8259, section 4).
 *
 * @param struct json_decoder *decoder
 *   The decoder, on the '{' of the object.
 * @param size_t level
 *   The number of arrays and objects around the members, with this object.
 *
 * @return struct json*
 *   The first member, which leads to the others. For {} the node that json_empty_object()
 *   makes. Otherwise NULL.
 */
static struct json *decode_object(struct json_decoder *decoder, size_t level) {
  static const struct list_form object_form = {.decode_child = decode_member, .closing_character = '}', .missing_comma = "a comma or } is expected here"};

  // Only an object without members closes here. A '}' behind a comma is no key.
  char first_character = next_part(decoder->tokenizer);
  if (first_character == '}') {
    return json_empty_object();
  }
  return decode_children(decoder, &object_form, level);
}

/** {@inheritdoc} */
static struct json *decode_value(struct json_decoder *decoder, size_t level) {
  char first_character = st_current_token(decoder->tokenizer);
  // One level more than the limit is refused, so the calls inside each other can't use up
  // the stack. RFC 8259 allows a limit (section 9).
  if ((first_character == '{' || first_character == '[') && level >= JSON_MAX_DEPTH) {
    return refuse(decoder, "arrays and objects lie too deep inside each other");
  }

  if (first_character == '{') {
    return decode_object(decoder, level + 1);
  }
  if (first_character == '[') {
    return decode_array(decoder, level + 1);
  }
  if (first_character == '"') {
    return decode_string(decoder);
  }
  if (first_character == '-' || is_digit(first_character)) {
    return decode_number(decoder);
  }
  return decode_word(decoder);
}

/** {@inheritdoc} */
struct json *json_decode_text(struct json_decoder *decoder) {
  (void)skip_white_space(decoder->tokenizer); // decode_value() looks at the character itself.
  struct json *tree = decode_value(decoder, 0);
  if (tree == NULL) {
    return NULL;
  }

  // Anything else than white space behind the value means that the text holds more than one
  // value, or that it is damaged.
  char next_character = next_part(decoder->tokenizer);
  if (next_character != '\0') {
    json_destroy(tree);
    return refuse(decoder, "nothing may follow the value");
  }
  return tree;
}
