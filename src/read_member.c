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
#include <str_number.h>
#include "../include/json_find.h"
#include "../include/json_members.h"
#include "error.h"
#include "member_reason.h"
#include "node.h"
#include "number_limits.h"

/**
 * Room for what is wrong with a limit: a few words, a number, and the closing zero byte.
 */
#define LIMIT_REASON_SIZE (STR_DOUBLE_TEXT_SIZE + 32)

/**
 * What follows the name of a member that has another type than the one that a call reads.
 */
static const char *const type_reasons[] = {
  [JSON_STRING] = "isn't a text",
  [JSON_NUMBER] = "isn't a number",
  [JSON_BOOLEAN] = "isn't true or false",
  [JSON_ARRAY] = "isn't an array",
  [JSON_OBJECT] = "isn't an object",
};

/**
 * What each call that reads a member gets.
 */
struct member_call {

  /**
   * The object. It may be NULL, which is refused.
   *
   * @var const struct json *object.
   */
  const struct json *object;

  /**
   * The name of the member. It may be NULL, which is refused.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Receives the reason of a refusal; NULL when the caller doesn't want it.
   *
   * @var struct json_error *error.
   */
  struct json_error *error;
};

/**
 * Refuse a call that is wrong itself, whatever the object has.
 *
 * @param const struct member_call *call
 *   The call.
 * @param const char *reason
 *   What is wrong with it.
 *
 * @return enum json_status
 *   JSON_BAD_ARGUMENT, for the caller to give back.
 */
static enum json_status refuse_call(const struct member_call *call, const char *reason) {
  json_internal_set_error(call->error, JSON_BAD_ARGUMENT, reason);
  return JSON_BAD_ARGUMENT;
}

/**
 * Refuse a member, with its name in the reason.
 *
 * @param const struct member_call *call
 *   The call.
 * @param enum json_status status
 *   The kind of the refusal.
 * @param const char *what_is_wrong
 *   What follows the name in the reason.
 *
 * @return enum json_status
 *   The same status, for the caller to give back.
 */
static enum json_status refuse_member(const struct member_call *call, enum json_status status, const char *what_is_wrong) {
  char reason[JSON_REASON_SIZE];
  json_internal_describe_member(call->name, what_is_wrong, reason);
  json_internal_set_error(call->error, status, reason);
  return status;
}

/**
 * Refuse a node that a member is read from, because it is no object.
 *
 * @param const struct member_call *call
 *   The call.
 *
 * @return enum json_status
 *   JSON_WRONG_TYPE, for the caller to give back.
 */
static enum json_status refuse_object(const struct member_call *call) {
  if (call->object->name == NULL) {
    json_internal_set_error(call->error, JSON_WRONG_TYPE, "the value isn't an object");
    return JSON_WRONG_TYPE;
  }

  // The node is a member itself, and the reason is about that one.
  const struct member_call call_of_object = {.object = call->object, .name = call->object->name, .error = call->error};
  return refuse_member(&call_of_object, JSON_WRONG_TYPE, type_reasons[JSON_OBJECT]);
}

/**
 * Find the member that a call reads, when it has the right type.
 *
 * @param const struct member_call *call
 *   The call.
 * @param enum json_type type
 *   The type that it reads, one of those in type_reasons.
 * @param const struct json **member_out
 *   Receives the member, and NULL after a refusal. It is NULL when the caller has no place for the
 *   value, which is refused.
 *
 * @return enum json_status
 *   JSON_OK when there is such a member, and the error says so. Otherwise why not.
 */
static enum json_status find_member(const struct member_call *call, enum json_type type, const struct json **member_out) {
  if (member_out == NULL) {
    return refuse_call(call, "there is no place for the value");
  }

  *member_out = NULL;
  if (call->object == NULL || call->name == NULL) {
    return refuse_call(call, (call->object == NULL) ? "there is no object" : "there is no name");
  }
  if (call->object->type != JSON_OBJECT) {
    return refuse_object(call);
  }

  const struct json *member = json_find(call->object, call->name);
  if (member == NULL) {
    return refuse_member(call, JSON_MEMBER_MISSING, "is missing");
  }
  if (member->type != type) {
    return refuse_member(call, JSON_WRONG_TYPE, type_reasons[type]);
  }
  *member_out = member;
  json_internal_clear_error(call->error);
  return JSON_OK;
}

/**
 * Refuse a number.
 *
 * @param const struct member_call *call
 *   The call.
 * @param enum json_status status
 *   What json_internal_look_at_number() gave, which isn't JSON_OK.
 * @param const struct number_limits *limits
 *   What the call asks of the number.
 *
 * @return enum json_status
 *   The same status, for the caller to give back.
 */
static enum json_status refuse_number(const struct member_call *call, enum json_status status, const struct number_limits *limits) {
  if (status == JSON_NOT_WHOLE) {
    return refuse_member(call, status, "isn't a whole number");
  }
  if (status == JSON_NOT_FINITE) {
    return refuse_member(call, status, "has a number that isn't finite");
  }

  bool is_too_small = (status == JSON_TOO_SMALL);
  char limit[STR_DOUBLE_TEXT_SIZE];
  str_write_short_double(is_too_small ? limits->minimum : limits->maximum, limit);
  char what_is_wrong[LIMIT_REASON_SIZE];
  (void)snprintf(what_is_wrong, sizeof(what_is_wrong), "is %s %s", is_too_small ? "below" : "above", limit); // It fits.
  return refuse_member(call, status, what_is_wrong);
}

/**
 * Read a member that is a number.
 *
 * @param const struct member_call *call
 *   The call.
 * @param const struct number_limits *limits
 *   What the call asks of the number.
 * @param double *value_out
 *   Receives the number, and NaN after a refusal. It may be NULL, which is refused.
 *
 * @return enum json_status
 *   JSON_OK for a number that the call takes. Otherwise why not.
 */
static enum json_status read_number(const struct member_call *call, const struct number_limits *limits, double *value_out) {
  if (value_out != NULL) {
    *value_out = (double)NAN;
  }

  // A limit that is NaN is in no order with the other one.
  if (!(limits->minimum <= limits->maximum)) {
    return refuse_call(call, "the least value is above the largest one, or a limit is NaN");
  }

  const struct json *member = NULL;
  enum json_status status = find_member(call, JSON_NUMBER, (value_out != NULL) ? &member : NULL);
  if (status != JSON_OK) {
    return status;
  }
  status = json_internal_look_at_number(member->number, limits);
  if (status != JSON_OK) {
    return refuse_number(call, status, limits);
  }
  *value_out = member->number;
  return JSON_OK;
}

/** {@inheritdoc} */
enum json_status json_read_double(const struct json *object, const char *name, double minimum, double maximum, double *value_out, struct json_error *error) {
  const struct member_call call = {.object = object, .name = name, .error = error};
  const struct number_limits limits = {.minimum = minimum, .maximum = maximum, .is_whole = false};
  return read_number(&call, &limits, value_out);
}

/** {@inheritdoc} */
enum json_status json_read_int(const struct json *object, const char *name, int minimum, int maximum, int *value_out, struct json_error *error) {
  const struct member_call call = {.object = object, .name = name, .error = error};
  const struct number_limits limits = {.minimum = minimum, .maximum = maximum, .is_whole = true};
  double number = 0.0;
  enum json_status status = read_number(&call, &limits, (value_out != NULL) ? &number : NULL);
  if (value_out != NULL) {
    *value_out = (status == JSON_OK) ? (int)number : INT_MIN;
  }
  return status;
}

/** {@inheritdoc} */
enum json_status json_read_size(const struct json *object, const char *name, size_t minimum, size_t maximum, size_t *value_out, struct json_error *error) {
  const struct member_call call = {.object = object, .name = name, .error = error};

  // Two sizes above 2^53 can be the same double, so they are compared as they are.
  if (minimum > maximum) {
    if (value_out != NULL) {
      *value_out = SIZE_MAX;
    }
    return refuse_call(&call, "the least value is above the largest one");
  }

  size_t largest = (maximum < JSON_LARGEST_WHOLE) ? maximum : (size_t)JSON_LARGEST_WHOLE;
  const struct number_limits limits = {.minimum = (double)minimum, .maximum = (double)largest, .is_whole = true};
  double number = 0.0;
  enum json_status status = read_number(&call, &limits, (value_out != NULL) ? &number : NULL);
  if (value_out != NULL) {
    *value_out = (status == JSON_OK) ? (size_t)number : SIZE_MAX;
  }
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
    return refuse_member(call, status, "is empty");
  }

  char what_is_wrong[LIMIT_REASON_SIZE];
  const char *order = (status == JSON_TOO_SMALL) ? "shorter" : "longer";
  (void)snprintf(what_is_wrong, sizeof(what_is_wrong), "is %s than %zu %s", order, limit, (limit == 1) ? "byte" : "bytes"); // It fits.
  return refuse_member(call, status, what_is_wrong);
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
 *   Receives the characters, only with JSON_OK. It may be NULL, which is refused.
 *
 * @return enum json_status
 *   JSON_OK for a text that the call takes. Otherwise why not.
 */
static enum json_status read_text(const struct member_call *call, size_t min_length, size_t max_length, const char **text_out) {
  const struct json *member = NULL;
  enum json_status status = find_member(call, JSON_STRING, (text_out != NULL) ? &member : NULL);
  if (status != JSON_OK) {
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
  if (text_out != NULL) {
    *text_out = NULL;
  }
  if (min_length > max_length || max_length == 0) {
    return refuse_call(&call, "the least length is above the greatest one, or the greatest one is 0");
  }

  return read_text(&call, min_length, max_length, text_out);
}

/** {@inheritdoc} */
enum json_status json_read_bool(const struct json *object, const char *name, bool *value_out, struct json_error *error) {
  const struct member_call call = {.object = object, .name = name, .error = error};
  const struct json *member = NULL;
  enum json_status status = find_member(&call, JSON_BOOLEAN, (value_out != NULL) ? &member : NULL);
  if (value_out != NULL) {
    *value_out = (status == JSON_OK && member->number > 0.0);
  }
  return status;
}

/** {@inheritdoc} */
enum json_status json_read_array(const struct json *object, const char *name, const struct json **array_out, struct json_error *error) {
  const struct member_call call = {.object = object, .name = name, .error = error};
  return find_member(&call, JSON_ARRAY, array_out);
}

/** {@inheritdoc} */
enum json_status json_read_object(const struct json *object, const char *name, const struct json **object_out, struct json_error *error) {
  const struct member_call call = {.object = object, .name = name, .error = error};
  return find_member(&call, JSON_OBJECT, object_out);
}
