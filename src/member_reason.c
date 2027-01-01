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
 * @file member_reason.c
 * @brief Write a reason that names a member.
 */

#include <stddef.h>
#include <stdio.h>
#include <str_copy.h>
#include <utf8.h>
#include "error.h"
#include "member_reason.h"

/**
 * The room for a name in a reason, with its closing zero byte.
 */
#define SHOWN_NAME_SIZE 80

/**
 * Copy the part of a name that a reason shows.
 *
 * @param const char *name
 *   The name.
 * @param char shown_out[static SHOWN_NAME_SIZE]
 *   Receives its first bytes, with a space for each control character.
 */
static void copy_shown_name(const char *name, char shown_out[static SHOWN_NAME_SIZE]) {
  str_copy_text_into(name, shown_out, SHOWN_NAME_SIZE);
  utf8_replace_controls(shown_out);
}

/** {@inheritdoc} */
void json_internal_describe_member(const char *name, const char *what_is_wrong, char reason_out[static JSON_REASON_SIZE]) {
  char shown_name[SHOWN_NAME_SIZE];
  copy_shown_name(name, shown_name);

  // The room is enough for this name with each text that the library puts behind it.
  (void)snprintf(reason_out, JSON_REASON_SIZE, "the member \"%s\" %s", shown_name, what_is_wrong);
}

/** {@inheritdoc} */
void json_internal_set_member_error(struct json_error *error, enum json_status status, const char *name, const char *what_is_wrong) {
  char reason[JSON_REASON_SIZE];
  json_internal_describe_member(name, what_is_wrong, reason);
  json_internal_set_error(error, status, reason);
}

/** {@inheritdoc} */
void json_internal_set_element_error(struct json_error *error, enum json_status status, const char *name, size_t element, const char *what_is_wrong) {
  char shown_name[SHOWN_NAME_SIZE];
  copy_shown_name(name, shown_name);
  char reason[JSON_REASON_SIZE];
  (void)snprintf(reason, sizeof(reason), "element %zu of the member \"%s\" %s", element, shown_name, what_is_wrong); // The header says why it fits.
  json_internal_set_error(error, status, reason);
}

/** {@inheritdoc} */
void json_internal_set_object_error(struct json_error *error, const struct json *node) {
  const char *name = json_name(node);
  if (name == NULL) {
    json_internal_set_error(error, JSON_WRONG_TYPE, "the value isn't an object");
  } else {
    json_internal_set_member_error(error, JSON_WRONG_TYPE, name, "isn't an object");
  }
}
