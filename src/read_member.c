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
 * @file read_member.c
 * @brief Read a member of an object with its limits, and say what is wrong with it.
 */

#include <limits.h>
#include <math.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "../include/json_members.h"
#include "member_call.h"
#include "node.h"
#include "number_limits.h"

/**
 * Read a member that is a number.
 *
 * @param const struct member_call *call
 *   The call.
 * @param const struct number_limits *limits
 *   What the call asks of the number.
 * @param double *number_out
 *   Receives the number, only with JSON_OK.
 *
 * @return enum json_status
 *   JSON_OK for a number that the call takes. Otherwise why not.
 */
static enum json_status read_number(const struct member_call *call, const struct number_limits *limits, double *number_out) {
  // A limit that is NaN is in no order with the other one.
  if (!(limits->minimum <= limits->maximum)) {
    return json_internal_refuse_call(call, "the least value is above the largest one, or a limit is NaN");
  }

  enum json_status status = JSON_OK;
  const struct json *member = json_internal_find_member(call, JSON_NUMBER, &status);
  if (member == NULL) {
    return status;
  }
  status = json_internal_look_at_number(member->number, limits);
  if (status != JSON_OK) {
    return json_internal_refuse_number(call, status, limits);
  }
  *number_out = member->number;
  return JSON_OK;
}

/** {@inheritdoc} */
enum json_status json_read_double(const struct json *object, const char *name, double minimum, double maximum, double *value_out, struct json_error *error) {
  const struct member_call call = {.object = object, .name = name, .error = error};
  if (value_out == NULL) {
    return json_internal_refuse_without_place(&call);
  }

  *value_out = (double)NAN;
  const struct number_limits limits = {.minimum = minimum, .maximum = maximum, .is_whole = false};
  return read_number(&call, &limits, value_out);
}

/** {@inheritdoc} */
enum json_status json_read_int(const struct json *object, const char *name, int minimum, int maximum, int *value_out, struct json_error *error) {
  const struct member_call call = {.object = object, .name = name, .error = error};
  if (value_out == NULL) {
    return json_internal_refuse_without_place(&call);
  }

  const struct number_limits limits = {.minimum = minimum, .maximum = maximum, .is_whole = true};
  double number = 0.0;
  enum json_status status = read_number(&call, &limits, &number);
  *value_out = (status == JSON_OK) ? (int)number : INT_MIN;
  return status;
}

/** {@inheritdoc} */
enum json_status json_read_size(const struct json *object, const char *name, size_t minimum, size_t maximum, size_t *value_out, struct json_error *error) {
  const struct member_call call = {.object = object, .name = name, .error = error};
  if (value_out == NULL) {
    return json_internal_refuse_without_place(&call);
  }

  // Two sizes above 2^53 can be the same double, so they are compared as they are.
  *value_out = SIZE_MAX;
  if (minimum > maximum) {
    return json_internal_refuse_call(&call, "the least value is above the largest one");
  }

  size_t largest = (maximum < JSON_LARGEST_WHOLE) ? maximum : (size_t)JSON_LARGEST_WHOLE;
  const struct number_limits limits = {.minimum = (double)minimum, .maximum = (double)largest, .is_whole = true};
  double number = 0.0;
  enum json_status status = read_number(&call, &limits, &number);
  *value_out = (status == JSON_OK) ? (size_t)number : SIZE_MAX;
  return status;
}

/**
 * Refuse a text because of its length.
 *
 * @param const struct member_call *call
 *   The call.
 * @param enum json_status status
 *   JSON_TOO_SMALL or JSON_TOO_LARGE.
 * @param size_t limit
 *   The length that the text doesn't keep to.
 *
 * @return enum json_status
 *   The same status, for the caller to give back.
 */
static enum json_status refuse_length(const struct member_call *call, enum json_status status, size_t limit) {
  if (status == JSON_TOO_SMALL && limit == 1) {
    return json_internal_refuse_member(call, status, "is empty");
  }

  char what_is_wrong[LIMIT_REASON_SIZE];
  const char *order = (status == JSON_TOO_SMALL) ? "shorter" : "longer";
  (void)snprintf(what_is_wrong, sizeof(what_is_wrong), "is %s than %zu %s", order, limit, (limit == 1) ? "byte" : "bytes"); // It fits.
  return json_internal_refuse_member(call, status, what_is_wrong);
}

/**
 * Read a member that is a text.
 *
 * @param const struct member_call *call
 *   The call.
 * @param size_t min_length
 *   The least number of bytes.
 * @param size_t max_length
 *   The greatest number of bytes, which isn't below the least one.
 * @param const char **text_out
 *   Receives the characters, only with JSON_OK.
 *
 * @return enum json_status
 *   JSON_OK for a text that the call takes. Otherwise why not.
 */
static enum json_status read_text(const struct member_call *call, size_t min_length, size_t max_length, const char **text_out) {
  enum json_status status = JSON_OK;
  const struct json *member = json_internal_find_member(call, JSON_STRING, &status);
  if (member == NULL) {
    return status;
  }

  size_t length = strlen(member->text);
  if (length < min_length) {
    return refuse_length(call, JSON_TOO_SMALL, min_length);
  }
  if (length > max_length) {
    return refuse_length(call, JSON_TOO_LARGE, max_length);
  }
  *text_out = member->text;
  return JSON_OK;
}

/** {@inheritdoc} */
enum json_status json_read_text(const struct json *object, const char *name, size_t min_length, size_t max_length, const char **text_out, struct json_error *error) {
  const struct member_call call = {.object = object, .name = name, .error = error};
  if (text_out == NULL) {
    return json_internal_refuse_without_place(&call);
  }

  *text_out = NULL;
  if (min_length > max_length || max_length == 0) {
    return json_internal_refuse_call(&call, "the least length is above the greatest one, or the greatest one is 0");
  }

  return read_text(&call, min_length, max_length, text_out);
}

/** {@inheritdoc} */
enum json_status json_read_bool(const struct json *object, const char *name, bool *value_out, struct json_error *error) {
  const struct member_call call = {.object = object, .name = name, .error = error};
  if (value_out == NULL) {
    return json_internal_refuse_without_place(&call);
  }

  enum json_status status = JSON_OK;
  const struct json *member = json_internal_find_member(&call, JSON_BOOLEAN, &status);
  *value_out = (member != NULL && member->number > 0.0);
  return status;
}

/**
 * Read a member that is an array or an object.
 *
 * @param const struct member_call *call
 *   The call.
 * @param enum json_type type
 *   JSON_ARRAY or JSON_OBJECT.
 * @param const struct json **container_out
 *   Receives the member, and NULL after a refusal. It may be NULL, which is refused.
 *
 * @return enum json_status
 *   JSON_OK when the member has the type. Otherwise why not.
 */
static enum json_status read_container(const struct member_call *call, enum json_type type, const struct json **container_out) {
  if (container_out == NULL) {
    return json_internal_refuse_without_place(call);
  }

  enum json_status status = JSON_OK;
  *container_out = json_internal_find_member(call, type, &status);
  return status;
}

/** {@inheritdoc} */
enum json_status json_read_array(const struct json *object, const char *name, const struct json **array_out, struct json_error *error) {
  const struct member_call call = {.object = object, .name = name, .error = error};
  return read_container(&call, JSON_ARRAY, array_out);
}

/** {@inheritdoc} */
enum json_status json_read_object(const struct json *object, const char *name, const struct json **object_out, struct json_error *error) {
  const struct member_call call = {.object = object, .name = name, .error = error};
  return read_container(&call, JSON_OBJECT, object_out);
}
