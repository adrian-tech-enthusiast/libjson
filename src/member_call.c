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
 * @file member_call.c
 * @brief What the calls that read a member have in common: they find it, and they say what is wrong
 *   with it.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <str_number.h>
#include "../include/json_find.h"
#include "error.h"
#include "member_call.h"
#include "member_reason.h"
#include "node.h"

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

/** {@inheritdoc} */
enum json_status json_internal_refuse_call(const struct member_call *call, const char *reason) {
  json_internal_set_error(call->error, JSON_BAD_ARGUMENT, reason);
  return JSON_BAD_ARGUMENT;
}

/** {@inheritdoc} */
enum json_status json_internal_refuse_without_place(const struct member_call *call) {
  return json_internal_refuse_call(call, "there is no place for the value");
}

/** {@inheritdoc} */
enum json_status json_internal_refuse_member(const struct member_call *call, enum json_status status, const char *what_is_wrong) {
  if (call->element > 0) {
    json_internal_set_element_error(call->error, status, call->name, call->element, what_is_wrong);
  } else {
    json_internal_set_member_error(call->error, status, call->name, what_is_wrong);
  }
  return status;
}

/**
 * Look whether a call has a name, and an object to read from.
 *
 * @param const struct member_call *call
 *   The call.
 *
 * @return enum json_status
 *   JSON_OK when it has both. Otherwise why not.
 */
static enum json_status look_at_object(const struct member_call *call) {
  if (call->object == NULL || call->name == NULL) {
    return json_internal_refuse_call(call, (call->object == NULL) ? "there is no object" : "there is no name");
  }
  if (call->object->type != JSON_OBJECT) {
    json_internal_set_object_error(call->error, call->object);
    return JSON_WRONG_TYPE;
  }
  return JSON_OK;
}

/** {@inheritdoc} */
enum json_status json_internal_refuse_type(const struct member_call *call, enum json_type type) {
  return json_internal_refuse_member(call, JSON_WRONG_TYPE, type_reasons[type]);
}

/** {@inheritdoc} */
const struct json* json_internal_find_any_member(const struct member_call *call, enum json_status *status_out) {
  *status_out = look_at_object(call);
  if (*status_out != JSON_OK) {
    return NULL;
  }

  const struct json *member = json_find(call->object, call->name);
  if (member == NULL) {
    *status_out = json_internal_refuse_member(call, JSON_MEMBER_MISSING, "is missing");
  }
  return member;
}

/** {@inheritdoc} */
const struct json* json_internal_find_member(const struct member_call *call, enum json_type type, enum json_status *status_out) {
  const struct json *member = json_internal_find_any_member(call, status_out);
  if (member == NULL) {
    return NULL;
  }
  if (type == JSON_ARRAY && member->type == JSON_NUMBERS) {
    *status_out = json_internal_refuse_member(call, JSON_WRONG_TYPE, "is a list of numbers, which json_read_numbers() reads");
    return NULL;
  }
  if (member->type != type) {
    *status_out = json_internal_refuse_type(call, type);
    return NULL;
  }
  json_internal_clear_error(call->error);
  return member;
}

/** {@inheritdoc} */
enum json_status json_internal_refuse_number(const struct member_call *call, enum json_status status, const struct number_limits *limits) {
  if (status == JSON_NOT_WHOLE) {
    return json_internal_refuse_member(call, status, "isn't a whole number");
  }
  if (status == JSON_NOT_FINITE) {
    return json_internal_refuse_member(call, status, "has a number that isn't finite");
  }

  bool is_too_small = (status == JSON_TOO_SMALL);
  char limit[STR_DOUBLE_TEXT_SIZE];
  str_write_short_double(is_too_small ? limits->minimum : limits->maximum, limit);
  char what_is_wrong[LIMIT_REASON_SIZE];
  (void)snprintf(what_is_wrong, sizeof(what_is_wrong), "is %s %s", is_too_small ? "below" : "above", limit); // It fits.
  return json_internal_refuse_member(call, status, what_is_wrong);
}
