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
 * @brief Find a value in a tree: by its name, by a path of names, or by its place in an array.
 *
 * A function that finds gives a pointer, and NULL for nothing. json_members.h has the calls that
 * say why a member can't be read.
 */

#ifndef JSON_FIND_H
#define JSON_FIND_H

#include <stddef.h>
#include "json_tree.h"

/**
 * Find a member of an object by its name.
 *
 * It walks from the first member to the one with the name. When a name stands twice in the
 * object, it finds the first one. To go through all members, json_next() is faster.
 *
 * @param const struct json *object
 *   The object, or NULL.
 * @param const char *name
 *   The whole name. The empty text is the empty name.
 *
 * @return const struct json*
 *   The value of the member, which stays in the tree. NULL when the object has no such member,
 *   the node is no object, or a pointer is NULL.
 */
const struct json* json_find(const struct json *object, const char *name);

/**
 * Find a value by its path, such as "employee.name".
 *
 * Each part of the path is the name of a member, and leads into its value. It has to be the whole
 * name, and the empty part is the empty name: "a..b" and "a.b" are two paths. A path doesn't lead
 * into an array: json_find_element() does.
 *
 * @param const struct json *node
 *   The object where the path begins, or NULL.
 * @param const char *path
 *   The path.
 * @param char delimiter
 *   The character between two names. A name that has this character can't be found, so take
 *   another one then. A zero byte is refused: json_find() takes one name.
 *
 * @return const struct json*
 *   The value, which stays in the tree. NULL when there is none, a pointer is NULL, or the
 *   delimiter is a zero byte.
 */
const struct json* json_find_path(const struct json *node, const char *path, char delimiter);

/**
 * Find an array by its path.
 *
 * @param const struct json *node
 *   The object where the path begins, or NULL.
 * @param const char *path
 *   The path, with points between its names, as json_find_path() reads it.
 *
 * @return const struct json*
 *   The array, also an empty one. NULL when there is nothing, or something else. A node of
 *   JSON_NUMBERS is something else here.
 */
const struct json* json_find_array(const struct json *node, const char *path);

/**
 * Find an object by its path.
 *
 * @param const struct json *node
 *   The object where the path begins, or NULL.
 * @param const char *path
 *   The path, with points between its names, as json_find_path() reads it.
 *
 * @return const struct json*
 *   The object, also an empty one. NULL when there is nothing, or something else.
 */
const struct json* json_find_object(const struct json *node, const char *path);

/**
 * Find an element of an array by its place.
 *
 * It walks from the first element to this one. To go through all of them, json_next() is faster.
 *
 * @param const struct json *array
 *   The array, or NULL.
 * @param size_t index
 *   The place, from 0.
 *
 * @return const struct json*
 *   The element, which stays in the array. NULL when the array has no such place, or the node
 *   isn't an array.
 */
const struct json* json_find_element(const struct json *array, size_t index);

#endif // JSON_FIND_H
