/**
 * @file decoder.c
 * @brief Read the values of a JSON text, from the outer one to the inner ones.
 */

#include <stddef.h>
#include <string.h>
#include <allocator.h>
#include <strutils.h>
#include "decoder.h"
#include "escape.h"
#include "node.h"

/**
 * The byte order mark of UTF-8, which some editors write at the start of a file. RFC 8259
 * lets a parser refuse it (section 8.1).
 */
static const char byte_order_mark[] = "\xEF\xBB\xBF";

/**
 * What an array and an object do differently, while their children are decoded.
 */
struct container_form {

  /**
   * The bracket behind the last child.
   *
   * @var char closing_bracket.
   */
  char closing_bracket;

  /**
   * The reason when neither a comma nor the closing bracket follows a child.
   *
   * @var const char *missing_comma.
   */
  const char *missing_comma;

  /**
   * Decode one child, an element or a member, and append it to the container. It returns 0
   * on success, and 1 when the text is refused or the memory is missing.
   *
   * @var int (*decode_child)(struct json_decoder *decoder, struct json *container, size_t level).
   */
  int (*decode_child)(struct json_decoder *decoder, struct json *container, size_t level);
};

/**
 * Decode the value at the position of the decoder, and move behind it.
 *
 * @param struct json_decoder *decoder
 *   The decoder.
 * @param size_t level
 *   The number of arrays and objects around the value: 0 for the text's own one.
 *
 * @return struct json*
 *   The node of the value; otherwise NULL.
 */
static struct json* decode_value(struct json_decoder *decoder, size_t level);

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
 * st_reader_skip_blanks() would skip every other control character too, and JSON allows none
 * of them here.
 *
 * @param struct json_decoder *decoder
 *   The decoder.
 */
static void skip_white_space(struct json_decoder *decoder) {
  while (is_white_space(*decoder->position)) {
    decoder->position++;
  }
}

/**
 * Take a bracket, a colon or a comma, with the white space before it.
 *
 * @param struct json_decoder *decoder
 *   The decoder. It moves past the white space in every case.
 * @param char sign
 *   The character.
 *
 * @return int
 *   0 when it was there, and the decoder is behind it; otherwise 1.
 */
static int take_sign(struct json_decoder *decoder, char sign) {
  skip_white_space(decoder);
  if (*decoder->position != sign) {
    return 1;
  }

  decoder->position++;
  return 0;
}

/**
 * Take a word of JSON.
 *
 * @param struct json_decoder *decoder
 *   The decoder.
 * @param const char *word
 *   The word.
 *
 * @return int
 *   0 when it was there, and the decoder is behind it; otherwise 1.
 */
static int take_word(struct json_decoder *decoder, const char *word) {
  size_t length = strlen(word);
  if (strncmp(decoder->position, word, length) != 0) {
    return 1;
  }

  decoder->position += length;
  return 0;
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
static struct json* decode_word(struct json_decoder *decoder) {
  if (take_word(decoder, "true") == 0) {
    return json_bool(1);
  }
  if (take_word(decoder, "false") == 0) {
    return json_bool(0);
  }
  if (take_word(decoder, "null") == 0) {
    return json_null();
  }
  decoder->reason = "a value is expected here";
  return NULL;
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
static struct json* decode_string(struct json_decoder *decoder) {
  char *text = json_internal_read_string(decoder);
  return json_internal_create_string(text);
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
static const char* skip_digits(const char *text) {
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
static const char* skip_whole_part(const char *text) {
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
static const char* skip_fraction(const char *text) {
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
static const char* skip_exponent(const char *text) {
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
 * Move past a JSON number: a minus sign or none, the whole part, a fraction or none, and an
 * exponent or none (RFC 8259, section 6).
 *
 * @param const char *text
 *   The text, on a minus sign or a digit.
 *
 * @return const char*
 *   What follows the number. NULL when it isn't one, such as "-", "1." and "1e", and also
 *   when it goes on with a character that numbers have, such as "01", "1-2" and "1.2.3".
 */
static const char* skip_number(const char *text) {
  const char *rest = (*text == '-') ? text + 1 : text;
  rest = skip_whole_part(rest);
  if (rest != NULL) {
    rest = skip_fraction(rest);
  }
  if (rest != NULL) {
    rest = skip_exponent(rest);
  }
  // strspn() is 0 at the end of the text too.
  if (rest != NULL && strspn(rest, "0123456789+-.eE") > 0) {
    return NULL;
  }
  return rest;
}

/**
 * Decode a number.
 *
 * libstr takes the point as the decimal sign in every language. A number that is too small
 * becomes the nearest double, or 0.
 *
 * @param struct json_decoder *decoder
 *   The decoder, on a minus sign or a digit.
 *
 * @return struct json*
 *   The node of the number; otherwise NULL.
 */
static struct json* decode_number(struct json_decoder *decoder) {
  const char *end = skip_number(decoder->position);
  if (end == NULL) {
    decoder->reason = "this is no JSON number";
    return NULL;
  }

  struct st_reader reader = {.rest = decoder->position};
  double number = 0.0;
  enum st_number_status status = st_reader_take_double(&reader, &number);
  if (status == ST_NUMBER_TOO_LARGE) {
    decoder->reason = "the number is too large for a double";
  }
  // Any other status than success means that the memory is missing, which has no reason of
  // its own here: skip_number() has seen that this is a number.
  if (status != ST_NUMBER_READ) {
    return NULL;
  }
  decoder->position = end;
  return json_number(number);
}

/**
 * Decode one element of an array, and append it.
 *
 * @param struct json_decoder *decoder
 *   The decoder, at the start of the element.
 * @param struct json *array
 *   The array.
 * @param size_t level
 *   The number of arrays and objects around the element, with this array.
 *
 * @return int
 *   0 on success; otherwise 1.
 */
static int decode_element(struct json_decoder *decoder, struct json *array, size_t level) {
  struct json *element = decode_value(decoder, level);
  if (element == NULL) {
    return 1;
  }

  json_internal_append_child(array, element);
  return 0;
}

/**
 * Decode the colon and the value of a member.
 *
 * @param struct json_decoder *decoder
 *   The decoder, behind the key.
 * @param size_t level
 *   The number of arrays and objects around the value, with the member's object.
 *
 * @return struct json*
 *   The node of the value; otherwise NULL.
 */
static struct json* decode_member_value(struct json_decoder *decoder, size_t level) {
  if (take_sign(decoder, ':') != 0) {
    decoder->reason = "a colon is expected here";
    return NULL;
  }

  skip_white_space(decoder);
  return decode_value(decoder, level);
}

/**
 * Decode one member of an object, and append it: its key, a colon and its value.
 *
 * @param struct json_decoder *decoder
 *   The decoder, at the start of the member.
 * @param struct json *object
 *   The object.
 * @param size_t level
 *   The number of arrays and objects around the value, with this object.
 *
 * @return int
 *   0 on success; otherwise 1.
 */
static int decode_member(struct json_decoder *decoder, struct json *object, size_t level) {
  if (*decoder->position != '"') {
    decoder->reason = "a key in double quotes is expected here";
    return 1;
  }

  char *key = json_internal_read_string(decoder);
  if (key == NULL) {
    return 1;
  }
  struct json *value = decode_member_value(decoder, level);
  if (value == NULL) {
    allocator_free(key);
    return 1;
  }
  value->key = key;
  json_internal_append_child(object, value);
  return 0;
}

/**
 * An array (RFC 8259, section 5) and an object (section 4).
 */
static const struct container_form array_form = {.closing_bracket = ']', .missing_comma = "a comma or ] is expected here", .decode_child = decode_element};
static const struct container_form object_form = {.closing_bracket = '}', .missing_comma = "a comma or } is expected here", .decode_child = decode_member};

/**
 * Decode all children of an array or an object, and its closing bracket.
 *
 * @param struct json_decoder *decoder
 *   The decoder, behind the opening bracket.
 * @param struct json *container
 *   The array or the object, which gets the children.
 * @param size_t level
 *   The number of arrays and objects around the children, with this one.
 *
 * @return int
 *   0 on success; otherwise 1.
 */
static int decode_children(struct json_decoder *decoder, struct json *container, size_t level) {
  const struct container_form *form = (container->type == JSON_ARRAY) ? &array_form : &object_form;
  // Only a container without children closes here. Behind a comma, a child is expected.
  if (take_sign(decoder, form->closing_bracket) == 0) {
    return 0;
  }

  int has_comma = 1;
  while (has_comma != 0) {
    skip_white_space(decoder);
    if (form->decode_child(decoder, container, level) != 0) {
      return 1;
    }
    has_comma = take_sign(decoder, ',') == 0;
  }

  if (take_sign(decoder, form->closing_bracket) != 0) {
    decoder->reason = form->missing_comma;
    return 1;
  }
  return 0;
}

/**
 * Decode an array or an object.
 *
 * @param struct json_decoder *decoder
 *   The decoder, on the opening bracket.
 * @param size_t level
 *   The number of arrays and objects around this one.
 *
 * @return struct json*
 *   The node of the container; otherwise NULL.
 */
static struct json* decode_container(struct json_decoder *decoder, size_t level) {
  // One level more than the limit is refused, so the calls inside each other can't use up
  // the stack. RFC 8259 allows a limit (section 9).
  if (level >= JSON_MAX_DEPTH) {
    decoder->reason = "arrays and objects lie too deep inside each other";
    return NULL;
  }

  struct json *container = (*decoder->position == '[') ? json_array() : json_object();
  if (container == NULL) {
    return NULL;
  }
  decoder->position++;
  if (decode_children(decoder, container, level + 1) != 0) {
    json_destroy(container);
    return NULL;
  }
  return container;
}

/** {@inheritdoc} */
static struct json* decode_value(struct json_decoder *decoder, size_t level) {
  char first_character = *decoder->position;
  if (first_character == '{' || first_character == '[') {
    return decode_container(decoder, level);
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
struct json* json_internal_decode_text(struct json_decoder *decoder) {
  // An editor doesn't show the mark, so the usual reason would point at a right character.
  size_t mark_length = strlen(byte_order_mark);
  if (strncmp(decoder->position, byte_order_mark, mark_length) == 0) {
    decoder->reason = "a byte order mark stands before the JSON text";
    return NULL;
  }

  skip_white_space(decoder);
  struct json *tree = decode_value(decoder, 0);
  if (tree == NULL) {
    return NULL;
  }

  // Anything else than white space behind the value means that the text holds more than one
  // value, or that it is damaged.
  skip_white_space(decoder);
  if (*decoder->position != '\0') {
    decoder->reason = "nothing may follow the value";
    json_destroy(tree);
    return NULL;
  }
  return tree;
}
