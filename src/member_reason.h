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
 * @file member_reason.h
 * @brief Write a reason that names a member.
 */

#ifndef MEMBER_REASON_H
#define MEMBER_REASON_H

#include <stddef.h>
#include "../include/json_status_codes.h"
#include "../include/json_tree.h"

/**
 * Write what is wrong with a member: the member "port" is missing.
 *
 * @param const char *name
 *   The name. It can be long and have every character. Its first 79 bytes are shown, and a space
 *   for each control character.
 * @param const char *what_is_wrong
 *   What follows the name, such as "is missing". It has at most 66 bytes, for
 *   which there is room behind the longest name.
 * @param char reason_out[static JSON_REASON_SIZE]
 *   Receives the reason.
 */
void json_internal_describe_member(const char *name, const char *what_is_wrong, char reason_out[static JSON_REASON_SIZE]);

/**
 * Write down what is wrong with a member.
 *
 * @param struct json_error *error
 *   Receives the reason; NULL when the caller doesn't want it.
 * @param enum json_status status
 *   The kind of the refusal.
 * @param const char *name
 *   The name of the member, as json_internal_describe_member() takes it.
 * @param const char *what_is_wrong
 *   What follows the name.
 */
void json_internal_set_member_error(struct json_error *error, enum json_status status, const char *name, const char *what_is_wrong);

/**
 * Write down what is wrong with one element of a member: element 3 of the member "sizes" is above
 * 64.
 *
 * @param struct json_error *error
 *   Receives the reason; NULL when the caller doesn't want it.
 * @param enum json_status status
 *   The kind of the refusal.
 * @param const char *name
 *   The name of the member, as json_internal_describe_member() takes it.
 * @param size_t element
 *   The place of the element, from 1. It is a number in an array of the program, so it has at most
 *   19 digits.
 * @param const char *what_is_wrong
 *   What follows the name. It has at most 35 bytes, for which there is room behind the longest name
 *   and the largest place.
 */
void json_internal_set_element_error(struct json_error *error, enum json_status status, const char *name, size_t element, const char *what_is_wrong);

/**
 * Write down that a node isn't an object, with its name when it has one.
 *
 * @param struct json_error *error
 *   Receives JSON_WRONG_TYPE and the reason; NULL when the caller doesn't want it.
 * @param const struct json *node
 *   The node, which isn't NULL.
 */
void json_internal_set_object_error(struct json_error *error, const struct json *node);

#endif // MEMBER_REASON_H
