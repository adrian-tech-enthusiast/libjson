/*
  +----------------------------------------------------------------------+
  | Copyright 2024-2026 Adrián Morelos                                   |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file decode_value.c
 * @brief Read the values of a JSON text, from the outer one to the inner ones. Strings and
 *   numbers have files of their own.
 *
 * Each function that reads a value gives its node only with JSON_OK. After every other status the
 * caller's pointer is as it was.
 */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <allocator.h>
#include <str_question.h>
#include "../include/json_text.h"
#include "decode_number.h"
#include "decode_string.h"
#include "decode_value.h"
#include "node.h"

/**
 * Decode the value at the position of the decoder, and move behind it.
 *
 * @param struct json_decoder *decoder
 *   The decoder.
 * @param size_t level
 *   The number of arrays and objects around the value: 0 for the text's own one.
 * @param struct json **value_out
 *   Receives the node of the value.
 *
 * @return enum json_status
 *   JSON_OK when the value is read. Otherwise why not.
 */
static enum json_status decode_value(struct json_decoder *decoder, size_t level, struct json **value_out);

/**
 * Give a new node to the caller, or say that there was no memory for it.
 *
 * @param struct json *node
 *   What a create function gave: the node, or NULL.
 * @param struct json **node_out
 *   Receives the node.
 *
 * @return enum json_status
 *   JSON_OK, or JSON_NO_MEMORY for NULL.
 */
static enum json_status give_node(struct json *node, struct json **node_out) {
  if (node == NULL) {
    return JSON_NO_MEMORY;
  }

  *node_out = node;
  return JSON_OK;
}

/**
 * Tell whether a character is white space of JSON.
 *
 * It is a space, a tab, a line feed or a carriage return (RFC 8259, section 2).
 *
 * @param char character
 *   The character.
 *
 * @return bool
 *   True when it is.
 */
static bool is_white_space(char character) {
  return character == ' ' || character == '\t' || character == '\n' || character == '\r';
}

/**
 * Move past the white space at the position. JSON allows no other control character there.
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
 * @return enum json_status
 *   JSON_OK when it was there, and the decoder is behind it. Otherwise JSON_WRONG_FORM, and the
 *   caller decides whether that is a mistake.
 */
static enum json_status take_sign(struct json_decoder *decoder, char sign) {
  skip_white_space(decoder);
  if (*decoder->position != sign) {
    return JSON_WRONG_FORM;
  }

  decoder->position++;
  return JSON_OK;
}

/**
 * Take a word of JSON.
 *
 * @param struct json_decoder *decoder
 *   The decoder.
 * @param const char *word
 *   The word.
 *
 * @return enum json_status
 *   JSON_OK when it was there, and the decoder is behind it. Otherwise JSON_WRONG_FORM, and the
 *   caller decides whether that is a mistake.
 */
static enum json_status take_word(struct json_decoder *decoder, const char *word) {
  const char *rest = str_text_after(decoder->position, word);
  if (rest == NULL) {
    return JSON_WRONG_FORM;
  }

  decoder->position = rest;
  return JSON_OK;
}

/**
 * Tell whether a text ends inside of a word of JSON, as "tr" does.
 *
 * @param const char *text
 *   The text.
 *
 * @return bool
 *   True when it is the beginning of a word and nothing more, also when it is empty.
 */
static bool ends_inside_word(const char *text) {
  return str_text_after("true", text) != NULL || str_text_after("false", text) != NULL || str_text_after("null", text) != NULL;
}

/**
 * Decode true, false or null (RFC 8259, section 3).
 *
 * @param struct json_decoder *decoder
 *   The decoder, on a character that begins no other value.
 * @param struct json **value_out
 *   Receives the node of the value.
 *
 * @return enum json_status
 *   JSON_OK when the value is read. Otherwise why not.
 */
static enum json_status decode_word(struct json_decoder *decoder, struct json **value_out) {
  struct json *node = NULL;
  if (take_word(decoder, "true") == JSON_OK) {
    node = json_bool(true);
  } else if (take_word(decoder, "false") == JSON_OK) {
    node = json_bool(false);
  } else if (take_word(decoder, "null") == JSON_OK) {
    node = json_null();
  } else {
    const char *stop = decoder->position;
    if (ends_inside_word(stop)) {
      stop += strlen(stop);
    }
    return json_internal_refuse(decoder, stop, "a value is expected here");
  }
  return give_node(node, value_out);
}

/**
 * Decode a string.
 *
 * @param struct json_decoder *decoder
 *   The decoder, on the opening quote.
 * @param struct json **value_out
 *   Receives the node of the string.
 *
 * @return enum json_status
 *   JSON_OK when the string is read. Otherwise why not.
 */
static enum json_status decode_string(struct json_decoder *decoder, struct json **value_out) {
  char *text = NULL;
  enum json_status status = json_internal_decode_string(decoder, &text);
  if (status != JSON_OK) {
    return status;
  }

  struct json *node = json_internal_create_string(text);
  return give_node(node, value_out);
}

/**
 * Decode a number.
 *
 * @param struct json_decoder *decoder
 *   The decoder, on a minus sign or a digit.
 * @param struct json **value_out
 *   Receives the node of the number.
 *
 * @return enum json_status
 *   JSON_OK when the number is read. Otherwise why not.
 */
static enum json_status decode_number(struct json_decoder *decoder, struct json **value_out) {
  double number = 0.0;
  enum json_status status = json_internal_decode_number(decoder, &number);
  if (status != JSON_OK) {
    return status;
  }

  struct json *node = json_number(number);
  return give_node(node, value_out);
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
 * @return enum json_status
 *   JSON_OK when the array has the element. Otherwise why not.
 */
static enum json_status decode_element(struct json_decoder *decoder, struct json *array, size_t level) {
  struct json *element = NULL;
  enum json_status status = decode_value(decoder, level, &element);
  if (status == JSON_OK) {
    json_internal_append_child(array, element);
  }
  return status;
}

/**
 * Decode the colon and the value of a member.
 *
 * @param struct json_decoder *decoder
 *   The decoder, behind the name.
 * @param size_t level
 *   The number of arrays and objects around the value, with the member's object.
 * @param struct json **value_out
 *   Receives the node of the value.
 *
 * @return enum json_status
 *   JSON_OK when the value is read. Otherwise why not.
 */
static enum json_status decode_member_value(struct json_decoder *decoder, size_t level, struct json **value_out) {
  if (take_sign(decoder, ':') != JSON_OK) {
    return json_internal_refuse(decoder, decoder->position, "a colon is expected here");
  }

  skip_white_space(decoder);
  return decode_value(decoder, level, value_out);
}

/**
 * Decode one member of an object, and append it: its name, a colon and its value.
 *
 * @param struct json_decoder *decoder
 *   The decoder, at the start of the member.
 * @param struct json *object
 *   The object.
 * @param size_t level
 *   The number of arrays and objects around the value, with this object.
 *
 * @return enum json_status
 *   JSON_OK when the object has the member. Otherwise why not.
 */
static enum json_status decode_member(struct json_decoder *decoder, struct json *object, size_t level) {
  if (*decoder->position != '"') {
    return json_internal_refuse(decoder, decoder->position, "a name in double quotes is expected here");
  }

  char *name = NULL;
  enum json_status status = json_internal_decode_string(decoder, &name);
  if (status != JSON_OK) {
    return status;
  }
  struct json *value = NULL;
  status = decode_member_value(decoder, level, &value);
  if (value == NULL) {
    allocator_free(name);
    return status;
  }
  value->name = name;
  json_internal_append_child(object, value);
  return JSON_OK;
}

/**
 * Decode one child of an array or an object, and append it.
 *
 * @param struct json_decoder *decoder
 *   The decoder, at the start of the child.
 * @param struct json *container
 *   The array, whose child is an element, or the object, whose child is a member.
 * @param size_t level
 *   The number of arrays and objects around the child, with this one.
 *
 * @return enum json_status
 *   JSON_OK when the container has the child. Otherwise why not.
 */
static enum json_status decode_child(struct json_decoder *decoder, struct json *container, size_t level) {
  if (container->type == JSON_ARRAY) {
    return decode_element(decoder, container, level);
  }
  return decode_member(decoder, container, level);
}

/**
 * Decode all children of an array (RFC 8259, section 5) or an object (section 4), and its
 * closing bracket.
 *
 * @param struct json_decoder *decoder
 *   The decoder, behind the opening bracket.
 * @param struct json *container
 *   The array or the object, which gets the children.
 * @param size_t level
 *   The number of arrays and objects around the children, with this one.
 *
 * @return enum json_status
 *   JSON_OK when the container is complete. Otherwise why not.
 */
static enum json_status decode_children(struct json_decoder *decoder, struct json *container, size_t level) {
  bool is_array = (container->type == JSON_ARRAY);
  char closing_bracket = is_array ? ']' : '}';

  // Only a container without children closes here. Behind a comma, a child is expected.
  if (take_sign(decoder, closing_bracket) == JSON_OK) {
    return JSON_OK;
  }

  bool has_comma = true;
  while (has_comma) {
    skip_white_space(decoder);
    enum json_status status = decode_child(decoder, container, level);
    if (status != JSON_OK) {
      return status;
    }
    has_comma = (take_sign(decoder, ',') == JSON_OK);
  }

  if (take_sign(decoder, closing_bracket) != JSON_OK) {
    const char *reason = is_array ? "a comma or ] is expected here" : "a comma or } is expected here";
    return json_internal_refuse(decoder, decoder->position, reason);
  }
  return JSON_OK;
}

/**
 * Decode an array or an object.
 *
 * @param struct json_decoder *decoder
 *   The decoder, on the opening bracket.
 * @param size_t level
 *   The number of arrays and objects around this one.
 * @param struct json **value_out
 *   Receives the node of the container.
 *
 * @return enum json_status
 *   JSON_OK when the container is read. Otherwise why not.
 */
static enum json_status decode_container(struct json_decoder *decoder, size_t level, struct json **value_out) {
  // One level more than the limit is refused, so the calls inside each other take 40 KiB of the
  // stack at most, or 160 without optimization. RFC 8259 allows a limit (section 9).
  if (level >= JSON_MAX_DEPTH) {
    return json_internal_refuse_size(decoder, "arrays and objects lie too deep inside each other");
  }

  struct json *container = (*decoder->position == '[') ? json_array() : json_object();
  if (container == NULL) {
    return JSON_NO_MEMORY;
  }
  decoder->position++;
  enum json_status status = decode_children(decoder, container, level + 1);
  if (status != JSON_OK) {
    json_destroy(&container);
    return status;
  }
  *value_out = container;
  return JSON_OK;
}

/** {@inheritdoc} */
static enum json_status decode_value(struct json_decoder *decoder, size_t level, struct json **value_out) {
  char first_character = *decoder->position;
  if (first_character == '{' || first_character == '[') {
    return decode_container(decoder, level, value_out);
  }
  if (first_character == '"') {
    return decode_string(decoder, value_out);
  }
  if (json_internal_is_number_start(first_character)) {
    return decode_number(decoder, value_out);
  }
  return decode_word(decoder, value_out);
}

/** {@inheritdoc} */
enum json_status json_internal_decode_value(struct json_decoder *decoder, struct json **value_out) {
  *value_out = NULL;
  skip_white_space(decoder);
  enum json_status status = decode_value(decoder, 0, value_out);

  // After a refusal, the position is the place of the mistake.
  if (status == JSON_OK) {
    skip_white_space(decoder);
  }
  return status;
}
