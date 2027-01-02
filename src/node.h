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
 * @file node.h
 * @brief What a node of the tree holds, and what the files of the library do with it.
 */

#ifndef NODE_H
#define NODE_H

#include "../include/json_status_codes.h"
#include "../include/json_tree.h"

/**
 * One value of a tree.
 *
 * What doesn't belong to its type is 0 or NULL. A tree has one node for each number of a text, so a
 * field more would be felt: a node has 72 bytes. The numbers of a JSON_NUMBERS stand in
 * number_block.h for this reason.
 */
struct json {

  /**
   * What the node is, never JSON_NONE.
   *
   * @var enum json_type type.
   */
  enum json_type type;

  /**
   * Why a JSON_ARRAY or a JSON_OBJECT could not take a child: the first reason. JSON_OK while it
   * has taken each one.
   *
   * @var enum json_status refusal.
   */
  enum json_status refusal;

  /**
   * The value of a JSON_NUMBER, and 1 for a JSON_BOOLEAN that is true.
   *
   * @var double number.
   */
  double number;

  /**
   * The characters of a JSON_STRING, in a block of their own.
   *
   * @var char *text.
   */
  char *text;

  /**
   * The name of the member, in a block of its own. NULL for an element of an array, and for a node
   * that isn't inside another one.
   *
   * @var char *name.
   */
  char *name;

  /**
   * The array or the object that the node is in. NULL for the root of a tree.
   *
   * @var struct json *container.
   */
  struct json *container;

  /**
   * The node before this one in the same container, or NULL.
   *
   * @var struct json *previous.
   */
  struct json *previous;

  /**
   * The node behind this one in the same container, or NULL.
   *
   * @var struct json *next.
   */
  struct json *next;

  /**
   * The first child of an array or an object, or NULL.
   *
   * @var struct json *first_child.
   */
  struct json *first_child;

  /**
   * The last child of an array or an object, or NULL.
   *
   * @var struct json *last_child.
   */
  struct json *last_child;
};

/**
 * Let an object remember why it could not take a member, for the one who writes the tree.
 *
 * @param struct json *object
 *   The object. Another node and NULL have no place for a reason, so nothing happens then.
 * @param enum json_status refusal
 *   The reason, which isn't JSON_OK. An earlier one stays.
 */
void json_internal_remember_refusal(struct json *object, enum json_status refusal);

/**
 * Create a string from characters that were made for it, or free them.
 *
 * @param char *text
 *   The characters, one block of liballocator. NULL when they couldn't be made.
 *
 * @return struct json*
 *   The node, which owns the characters. NULL when there is not enough memory, and they are freed
 *   then.
 */
struct json* json_internal_create_string(char *text);

/**
 * Link a node to the end of a container. Nobody asks whether that is allowed.
 *
 * @param struct json *container
 *   The array or the object.
 * @param struct json *child
 *   The node, the root of its own tree. In an object it has its name already, and in an array
 *   it has none.
 */
void json_internal_append_child(struct json *container, struct json *child);

#endif // NODE_H
