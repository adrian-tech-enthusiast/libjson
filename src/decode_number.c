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

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <str_number.h>
#include "decode_number.h"

/**
 * Move past one digit or more.
 *
 * @param const char **place
 *   The place in the text. It moves to the first character that is no digit.
 *
 * @return enum json_status
 *   JSON_OK when there was a digit. Otherwise JSON_WRONG_FORM.
 */
static enum json_status skip_digits(const char **place) {
  size_t digit_count = str_digits_length(*place);
  *place += digit_count;
  return (digit_count > 0) ? JSON_OK : JSON_WRONG_FORM;
}

/**
 * Move past the whole part of a number: '0' alone, or a digit from 1 to 9 with any digits
 * behind it.
 *
 * @param const char **place
 *   The place in the text, behind the sign. It moves to what follows the whole part. Behind
 *   the '0' of "01" that is another digit, which begins neither of the other parts.
 *
 * @return enum json_status
 *   JSON_OK, or JSON_WRONG_FORM when there is no digit.
 */
static enum json_status skip_whole_part(const char **place) {
  if (**place == '0') {
    (*place)++;
    return JSON_OK;
  }
  return skip_digits(place);
}

/**
 * Move past the fraction of a number, if it has one: a point with one digit or more.
 *
 * @param const char **place
 *   The place in the text, behind the whole part. It moves to what follows the fraction.
 *
 * @return enum json_status
 *   JSON_OK, also without a point. JSON_WRONG_FORM when no digit follows the point.
 */
static enum json_status skip_fraction(const char **place) {
  if (**place != '.') {
    return JSON_OK;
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
 * @return enum json_status
 *   JSON_OK, also without one of the letters. JSON_WRONG_FORM when the digits are missing.
 */
static enum json_status skip_exponent(const char **place) {
  if (**place != 'e' && **place != 'E') {
    return JSON_OK;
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
 * @return enum json_status
 *   JSON_OK for a number. JSON_WRONG_FORM for something else, such as "-", "1." and "1e", and also
 *   when it goes on with a character that numbers have, such as "01", "1-2" and "1.2.3".
 */
static enum json_status skip_number(const char **place) {
  if (**place == '-') {
    (*place)++;
  }
  if (skip_whole_part(place) != JSON_OK || skip_fraction(place) != JSON_OK || skip_exponent(place) != JSON_OK) {
    return JSON_WRONG_FORM;
  }

  // strspn() is 0 at the end of the text too.
  return (strspn(*place, "0123456789+-.eE") > 0) ? JSON_WRONG_FORM : JSON_OK;
}

/** {@inheritdoc} */
bool json_internal_is_number_start(char character) {
  return character == '-' || str_is_digit(character);
}

/** {@inheritdoc} */
enum json_status json_internal_decode_number(struct json_decoder *decoder, double *number_out) {
  const char *start = decoder->position;
  const char *end = start;
  if (skip_number(&end) != JSON_OK) {
    return json_internal_refuse(decoder, end, "this is no JSON number");
  }

  size_t length = (size_t)(end - start);
  enum str_status status = str_parse_double_characters(start, length, number_out);
  if (status == STR_TOO_LARGE) {
    return json_internal_refuse_size(decoder, "the number is too large for a double");
  }

  // skip_number() has seen that this is a number, so only the memory can be missing.
  if (status != STR_OK) {
    return JSON_NO_MEMORY;
  }
  decoder->position = end;
  return JSON_OK;
}
