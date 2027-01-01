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
 * @file encode.c
 * @brief Write a tree as a JSON text, or say why it can't be written. decode.c goes the other way.
 */

#include <stddef.h>
#include <stdio.h>
#include <str_buffer.h>
#include <str_copy.h>
#include <utf8.h>
#include "../include/json_text.h"
#include "encode_value.h"
#include "error.h"
#include "node.h"

/**
 * The room that a text begins with. It grows with the text.
 */
#define FIRST_TEXT_SIZE 100

/**
 * The room for a name in a reason, with its closing zero byte.
 */
#define SHOWN_NAME_SIZE 80

/**
 * Find the name that stands nearest to a node: its own, or the one of a node around it.
 *
 * @param const struct json *node
 *   The node.
 *
 * @return const struct json*
 *   The node with the name. NULL when no node on the way to the root has one.
 */
static const struct json* find_named_node(const struct json *node) {
  const struct json *current = node;
  while (current != NULL && current->name == NULL) {
    current = current->container;
  }
  return current;
}

/**
 * Write a reason about a node, with the name that stands nearest to it.
 *
 * @param const struct json *node
 *   The node.
 * @param const char *reason
 *   The reason when no node around it has a name.
 * @param const char *reason_of_member
 *   What follows the name otherwise.
 * @param char reason_out[static JSON_REASON_SIZE]
 *   Receives the whole reason.
 */
static void describe_node(const struct json *node, const char *reason, const char *reason_of_member, char reason_out[static JSON_REASON_SIZE]) {
  const struct json *named = find_named_node(node);
  if (named == NULL) {
    str_copy_text_into(reason, reason_out, JSON_REASON_SIZE);
    return;
  }

  // A name can have everything, and it can be long.
  char name[SHOWN_NAME_SIZE];
  str_copy_text_into(named->name, name, sizeof(name));
  utf8_replace_controls(name);

  // The room is enough for this name with each of the texts below.
  (void)snprintf(reason_out, JSON_REASON_SIZE, "the member \"%s\" %s", name, reason_of_member);
}

/**
 * Write down why a tree can't be written.
 *
 * @param struct json_error *error
 *   Receives the reason; NULL when the caller doesn't want it.
 * @param enum json_status status
 *   The kind of the refusal.
 * @param const struct json *wrong_node
 *   The node that can't be written.
 */
static void set_error_of_tree(struct json_error *error, enum json_status status, const struct json *wrong_node) {
  if (status == JSON_NO_MEMORY) {
    json_internal_set_error(error, status, "the memory is missing");
    return;
  }
  if (status == JSON_TOO_LARGE) {
    json_internal_set_error(error, status, "arrays and objects lie too deep inside each other");
    return;
  }

  char reason[JSON_REASON_SIZE];
  if (status == JSON_NOT_FINITE) {
    describe_node(wrong_node, "a number isn't finite", "has a number that isn't finite", reason);
  } else {
    describe_node(wrong_node, "a node was added without a name, or it is in a tree already", "got a node without a name, or one that is in a tree already", reason);
  }
  json_internal_set_error(error, status, reason);
}

/** {@inheritdoc} */
char* json_encode(const struct json *node, struct json_error *error) {
  if (node == NULL) {
    json_internal_set_error(error, JSON_BAD_ARGUMENT, "there is no node");
    return NULL;
  }

  struct str_buffer *buffer = str_buffer_create(FIRST_TEXT_SIZE);
  const struct json *wrong_node = NULL;
  enum json_status status = json_internal_encode_value(buffer, node, 0, &wrong_node);
  if (status != JSON_OK) {
    str_buffer_destroy(&buffer);
    set_error_of_tree(error, status, wrong_node);
    return NULL;
  }

  // Without memory it gives NULL, also when there was none for the buffer itself.
  char *text = str_buffer_finish(&buffer);
  if (text == NULL) {
    json_internal_set_error(error, JSON_NO_MEMORY, "the memory is missing");
  } else {
    json_internal_clear_error(error);
  }
  return text;
}
