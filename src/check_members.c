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
 * @file check_members.c
 * @brief Refuse the members of an object that a program doesn't know, or that are there twice.
 */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <allocator_size.h>
#include "../include/json_find.h"
#include "../include/json_members.h"
#include "error.h"
#include "member_reason.h"
#include "node.h"

/**
 * Say what is wrong with a call, whatever the object has.
 *
 * @param const struct json *object
 *   The object, or NULL.
 * @param const char *const *names
 *   The names that the program knows, or NULL.
 * @param size_t name_count
 *   How many there are.
 *
 * @return const char*
 *   What is wrong; NULL when the call is right.
 */
static const char* find_wrong_argument(const struct json *object, const char *const *names, size_t name_count) {
  if (object == NULL) {
    return "there is no object";
  }
  if (names == NULL && name_count > 0) {
    return "there is no list of names";
  }
  if (!allocator_is_possible(name_count, sizeof(*names))) {
    return "the number of names is above what a list can have";
  }
  for (size_t i = 0; i < name_count; i++) {
    if (names[i] == NULL) {
      return "a name in the list is missing";
    }
  }
  return NULL;
}

/**
 * Tell whether a name is in a list.
 *
 * @param const char *name
 *   The name.
 * @param const char *const *names
 *   The list.
 * @param size_t name_count
 *   How many names it has.
 *
 * @return bool
 *   True when it is.
 */
static bool is_known(const char *name, const char *const *names, size_t name_count) {
  for (size_t i = 0; i < name_count; i++) {
    if (strcmp(name, names[i]) == 0) {
      return true;
    }
  }
  return false;
}

/**
 * Find the first member that a program doesn't know, or that is there for the second time.
 *
 * @param const struct json *object
 *   The object.
 * @param const char *const *names
 *   The names that the program knows.
 * @param const struct json **wrong_out
 *   Receives the member, and NULL when there is none.
 * @param size_t name_count
 *   How many names there are.
 *
 * @return enum json_status
 *   JSON_OK, JSON_MEMBER_UNKNOWN or JSON_MEMBER_TWICE.
 */
static enum json_status find_wrong_member(const struct json *object, const char *const *names, const struct json **wrong_out, size_t name_count) {
  for (const struct json *member = object->first_child; member != NULL; member = member->next) {
    *wrong_out = member;
    if (!is_known(member->name, names, name_count)) {
      return JSON_MEMBER_UNKNOWN;
    }

    // It gives the first one with the name. All members before this one are known and different, so
    // there are never more of them than names.
    if (json_find(object, member->name) != member) {
      return JSON_MEMBER_TWICE;
    }
  }
  *wrong_out = NULL;
  return JSON_OK;
}

/** {@inheritdoc} */
enum json_status json_check_members(const struct json *object, const char *const *names, const struct json **wrong_out, size_t name_count, struct json_error *error) {
  // The caller may not want the member, and its name is needed here.
  const struct json *own_place = NULL;
  const struct json **wrong_place = (wrong_out != NULL) ? wrong_out : &own_place;
  *wrong_place = NULL;
  const char *wrong_argument = find_wrong_argument(object, names, name_count);
  if (wrong_argument != NULL) {
    json_refuse(error, JSON_BAD_ARGUMENT, wrong_argument);
    return JSON_BAD_ARGUMENT;
  }
  if (object->type != JSON_OBJECT) {
    json_internal_set_object_error(error, object);
    return JSON_WRONG_TYPE;
  }

  enum json_status status = find_wrong_member(object, names, wrong_place, name_count);
  if (status == JSON_OK) {
    json_internal_clear_error(error);
  } else {
    json_internal_set_member_error(error, status, (*wrong_place)->name, (status == JSON_MEMBER_TWICE) ? "is there twice" : "is unknown");
  }
  return status;
}
