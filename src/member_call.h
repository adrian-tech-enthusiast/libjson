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
 * @file member_call.h
 * @brief What the calls that read a member have in common: they find it, and they say what is wrong
 *   with it.
 */

#ifndef MEMBER_CALL_H
#define MEMBER_CALL_H

#include <stddef.h>
#include <str_number.h>
#include "../include/json_status_codes.h"
#include "../include/json_tree.h"
#include "number_limits.h"

/**
 * Room for what is wrong with a limit: a few words, a number, and the closing zero byte.
 */
#define LIMIT_REASON_SIZE (STR_DOUBLE_TEXT_SIZE + 32)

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
   * The element of the member that a refusal is about, from 1. 0 when it is the member itself.
   *
   * @var size_t element.
   */
  size_t element;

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
enum json_status json_internal_refuse_call(const struct member_call *call, const char *reason);

/**
 * Refuse a call that has no place for the value.
 *
 * @param const struct member_call *call
 *   The call.
 *
 * @return enum json_status
 *   JSON_BAD_ARGUMENT, for the caller to give back.
 */
enum json_status json_internal_refuse_without_place(const struct member_call *call);

/**
 * Refuse a member or one of its elements, with the name of the member in the reason.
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
enum json_status json_internal_refuse_member(const struct member_call *call, enum json_status status, const char *what_is_wrong);

/**
 * Refuse a member or an element that has another type than the one that is read.
 *
 * @param const struct member_call *call
 *   The call.
 * @param enum json_type type
 *   The type that is read: JSON_STRING, JSON_NUMBER, JSON_BOOLEAN, JSON_ARRAY or JSON_OBJECT.
 *
 * @return enum json_status
 *   JSON_WRONG_TYPE, for the caller to give back.
 */
enum json_status json_internal_refuse_type(const struct member_call *call, enum json_type type);

/**
 * Find the member that a call reads, whatever its type.
 *
 * @param const struct member_call *call
 *   The call.
 * @param enum json_status *status_out
 *   Receives JSON_OK when there is such a member, and otherwise why not.
 *
 * @return const struct json*
 *   The member, or NULL. The error says why there is none, and with a member it stays as it is.
 */
const struct json* json_internal_find_any_member(const struct member_call *call, enum json_status *status_out);

/**
 * Find the member that a call reads, when it has the right type.
 *
 * @param const struct member_call *call
 *   The call.
 * @param enum json_type type
 *   The type that it reads, one of those of json_internal_refuse_type().
 * @param enum json_status *status_out
 *   Receives JSON_OK when there is such a member, and otherwise why not. The error says the same.
 *
 * @return const struct json*
 *   The member, or NULL.
 */
const struct json* json_internal_find_member(const struct member_call *call, enum json_type type, enum json_status *status_out);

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
enum json_status json_internal_refuse_number(const struct member_call *call, enum json_status status, const struct number_limits *limits);

#endif // MEMBER_CALL_H
