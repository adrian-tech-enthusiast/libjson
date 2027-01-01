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
 * @file json_find.h
 * @brief Find a value in a tree: by a path of names, or by its place in an array.
 */

#ifndef JSON_FIND_H
#define JSON_FIND_H

#include <stddef.h>
#include "json_tree.h"

/**
 * Find a value by its path, such as "employee.name".
 *
 * Each part of the path is the name of a member, and leads into its value. It has to be the
 * whole name, and the empty part is the empty name: "a..b" and "a.b" are two paths, and ""
 * looks for a member with an empty name. A path doesn't lead into an array:
 * json_find_node_by_index() does. When a name stands twice in an object, it finds the first
 * one.
 *
 * In each object on the way, it walks from the first member to the one with the name. To go
 * through all of them, json_next() is faster.
 *
 * @param const struct json *node
 *   The object where the path begins, or NULL.
 * @param const char *path
 *   The path.
 * @param char delimiter
 *   The character between two names. A name that has this character can't be found, so take
 *   another one then. With '\0' the whole path is one name.
 *
 * @return const struct json*
 *   The value, which stays in the tree. NULL when there is none, or a pointer is NULL.
 */
const struct json* json_find_node(const struct json *node, const char *path, char delimiter);

/**
 * Find an element of an array by its place.
 *
 * It walks from the first element to this one. To go through all of them, json_next() is
 * faster.
 *
 * @param const struct json *array
 *   The array, or NULL.
 * @param size_t index
 *   The place, from 0.
 *
 * @return const struct json*
 *   The element, which stays in the array. NULL when the array has no such place, or the
 *   node isn't an array.
 */
const struct json* json_find_node_by_index(const struct json *array, size_t index);

/**
 * Find an array by its path.
 *
 * @param const struct json *node
 *   The object where the path begins, or NULL.
 * @param const char *path
 *   The path, with points between its names, as json_find_node() reads it.
 *
 * @return const struct json*
 *   The array, also an empty one. NULL when there is nothing, or something else.
 */
const struct json* json_get_array(const struct json *node, const char *path);

/**
 * Find an object by its path.
 *
 * @param const struct json *node
 *   The object where the path begins, or NULL.
 * @param const char *path
 *   The path, with points between its names, as json_find_node() reads it.
 *
 * @return const struct json*
 *   The object, also an empty one. NULL when there is nothing, or something else.
 */
const struct json* json_get_object(const struct json *node, const char *path);

#endif // JSON_FIND_H
