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
 */

#include <stddef.h>
#include <string.h>
#include <allocator.h>
#include <strutils.h>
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
  const char *rest = st_text_after(decoder->position, word);
  if (rest == NULL) {
    return 1;
  }

  decoder->position = rest;
  return 0;
}

/**
 * Tell whether a text ends inside of a word of JSON, as "tr" does.
 *
 * @param const char *text
 *   The text.
 *
 * @return int
 *   1 when it is the beginning of a word and nothing more, also when it is empty; otherwise 0.
 */
static int ends_inside_word(const char *text) {
  return st_text_after("true", text) != NULL || st_text_after("false", text) != NULL || st_text_after("null", text) != NULL;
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

  const char *stop = decoder->position;
  if (ends_inside_word(stop)) {
    stop += strlen(stop);
  }
  json_internal_refuse(decoder, stop, "a value is expected here");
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
  char *text = json_internal_decode_string(decoder);
  return json_internal_create_string(text);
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
    json_internal_refuse(decoder, decoder->position, "a colon is expected here");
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
    json_internal_refuse(decoder, decoder->position, "a key in double quotes is expected here");
    return 1;
  }

  char *key = json_internal_decode_string(decoder);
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
 * Decode one child of an array or an object, and append it.
 *
 * @param struct json_decoder *decoder
 *   The decoder, at the start of the child.
 * @param struct json *container
 *   The array, whose child is an element, or the object, whose child is a member.
 * @param size_t level
 *   The number of arrays and objects around the child, with this one.
 *
 * @return int
 *   0 on success; otherwise 1.
 */
static int decode_child(struct json_decoder *decoder, struct json *container, size_t level) {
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
 * @return int
 *   0 on success; otherwise 1.
 */
static int decode_children(struct json_decoder *decoder, struct json *container, size_t level) {
  int is_array = (container->type == JSON_ARRAY);
  char closing_bracket = (is_array != 0) ? ']' : '}';

  // Only a container without children closes here. Behind a comma, a child is expected.
  if (take_sign(decoder, closing_bracket) == 0) {
    return 0;
  }

  int has_comma = 1;
  while (has_comma != 0) {
    skip_white_space(decoder);
    if (decode_child(decoder, container, level) != 0) {
      return 1;
    }
    has_comma = (take_sign(decoder, ',') == 0);
  }

  if (take_sign(decoder, closing_bracket) != 0) {
    const char *reason = (is_array != 0) ? "a comma or ] is expected here" : "a comma or } is expected here";
    json_internal_refuse(decoder, decoder->position, reason);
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
  // One level more than the limit is refused, so the calls inside each other take 40 KiB of the
  // stack at most, or 160 without optimization. RFC 8259 allows a limit (section 9).
  if (level >= JSON_MAX_DEPTH) {
    json_internal_refuse(decoder, decoder->position, "arrays and objects lie too deep inside each other");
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
  if (json_internal_is_number_start(first_character)) {
    return json_internal_decode_number(decoder);
  }
  return decode_word(decoder);
}

/** {@inheritdoc} */
struct json* json_internal_decode_value(struct json_decoder *decoder) {
  skip_white_space(decoder);
  struct json *value = decode_value(decoder, 0);

  // After a refusal, the position is the place of the mistake.
  if (value != NULL) {
    skip_white_space(decoder);
  }
  return value;
}
