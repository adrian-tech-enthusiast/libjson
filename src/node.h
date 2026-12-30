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

#include "../include/json.h"

/**
 * One value of a tree.
 *
 * What doesn't belong to its type is 0 or NULL.
 */
struct json {

  /**
   * What the node is, never JSON_NONE.
   *
   * @var enum json_type type.
   */
  enum json_type type;

  /**
   * The value of a JSON_BOOLEAN: 1 for true, and 0 for false.
   *
   * @var int is_true.
   */
  int is_true;

  /**
   * The value of a JSON_NUMBER, which is finite.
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
   * The name of the member, in a block of its own. A node that was taken out of its object
   * keeps it, until it is added somewhere. NULL for an element of an array, and for a node
   * that never was in an object.
   *
   * @var char *key.
   */
  char *key;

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
 * Create a string from characters that were made for it, or free them.
 *
 * @param char *text
 *   The characters, one block of liballocator. NULL when they couldn't be made.
 *
 * @return struct json*
 *   The node, which owns the characters. NULL when the memory is missing, and they are freed
 *   then.
 */
struct json* json_internal_create_string(char *text);

/**
 * Link a node to the end of a container. Nobody asks whether that is allowed.
 *
 * @param struct json *container
 *   The array or the object.
 * @param struct json *child
 *   The node, the root of its own tree. In an object it has its key already, and in an array
 *   it has none.
 */
void json_internal_append_child(struct json *container, struct json *child);

#endif // NODE_H
