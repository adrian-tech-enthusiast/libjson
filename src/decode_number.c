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

/** {@inheritdoc} */
int json_internal_is_number_start(char character) {
  return character == '-' || is_digit(character);
}

/** {@inheritdoc} */
struct json* json_internal_decode_number(struct json_decoder *decoder) {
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
