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
 * @file decode_number.c
 * @brief Read a number of a JSON text, as RFC 8259 has it in section 6.
 */

#include <stddef.h>
#include <string.h>
#include <strutils.h>
#include "../include/json.h"
#include "decode_number.h"

/**
 * Move past one digit or more.
 *
 * @param const char **place
 *   The place in the text. It moves to the first character that is no digit.
 *
 * @return int
 *   0 when there was a digit; otherwise 1.
 */
static int skip_digits(const char **place) {
  size_t digit_count = st_digits_length(*place);
  *place += digit_count;
  return (digit_count > 0) ? 0 : 1;
}

/**
 * Move past the whole part of a number: '0' alone, or a digit from 1 to 9 with any digits
 * behind it.
 *
 * @param const char **place
 *   The place in the text, behind the sign. It moves to what follows the whole part. Behind
 *   the '0' of "01" that is another digit, which begins neither of the other parts.
 *
 * @return int
 *   0 on success; 1 when there is no digit.
 */
static int skip_whole_part(const char **place) {
  if (**place == '0') {
    (*place)++;
    return 0;
  }
  return skip_digits(place);
}

/**
 * Move past the fraction of a number, if it has one: a point with one digit or more.
 *
 * @param const char **place
 *   The place in the text, behind the whole part. It moves to what follows the fraction.
 *
 * @return int
 *   0 on success, also without a point; 1 when no digit follows the point.
 */
static int skip_fraction(const char **place) {
  if (**place != '.') {
    return 0;
  }

  (*place)++;
  return skip_digits(place);
}

/**
 * Move past the exponent of a number, if it has one: 'e' or 'E', a sign or none, and one digit
 * or more.
 *
 * @param const char **place
 *   The place in the text, behind the fraction. It moves to what follows the exponent.
 *
 * @return int
 *   0 on success, also without one of the letters; 1 when the digits are missing.
 */
static int skip_exponent(const char **place) {
  if (**place != 'e' && **place != 'E') {
    return 0;
  }

  (*place)++;
  if (**place == '+' || **place == '-') {
    (*place)++;
  }
  return skip_digits(place);
}

/**
 * Move past a JSON number: a minus sign or none, the whole part, a fraction or none, and an
 * exponent or none (RFC 8259, section 6).
 *
 * @param const char **place
 *   The place in the text, on a minus sign or a digit. It moves to what follows the number,
 *   or to the character that is wrong.
 *
 * @return int
 *   0 on success. 1 when it is no number, such as "-", "1." and "1e", and also when it goes on
 *   with a character that numbers have, such as "01", "1-2" and "1.2.3".
 */
static int skip_number(const char **place) {
  if (**place == '-') {
    (*place)++;
  }
  if (skip_whole_part(place) != 0 || skip_fraction(place) != 0 || skip_exponent(place) != 0) {
    return 1;
  }

  // strspn() is 0 at the end of the text too.
  return (strspn(*place, "0123456789+-.eE") > 0) ? 1 : 0;
}

/** {@inheritdoc} */
int json_internal_is_number_start(char character) {
  return character == '-' || st_is_digit(character);
}

/** {@inheritdoc} */
struct json* json_internal_decode_number(struct json_decoder *decoder) {
  const char *end = decoder->position;
  if (skip_number(&end) != 0) {
    json_internal_refuse(decoder, end, "this is no JSON number");
    return NULL;
  }

  struct st_reader reader = {.rest = decoder->position};
  double number = 0.0;
  enum st_number_status status = st_reader_take_double(&reader, &number);
  if (status == ST_NUMBER_TOO_LARGE) {
    json_internal_refuse(decoder, decoder->position, "the number is too large for a double");
  }

  // Any other status than success means that the memory is missing, which has no reason of
  // its own here: skip_number() has seen that this is a number.
  if (status != ST_NUMBER_READ) {
    return NULL;
  }
  decoder->position = end;
  return json_number(number);
}
