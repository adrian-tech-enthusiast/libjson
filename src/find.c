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
 * @file find.c
 * @brief Find a node in a tree: by its name, by its path or by its place.
 */

#include <stddef.h>
#include <string.h>
#include <str_question.h>
#include "../include/json_find.h"
#include "node.h"

/**
 * One name in a path, such as "city" in "employee.city".
 */
struct path_name {

  /**
   * Its first character, in the path itself.
   *
   * @var const char *start.
   */
  const char *start;

  /**
   * The number of its characters. It can be 0.
   *
   * @var size_t length.
   */
  size_t length;
};

/**
 * Read the name at the start of a path.
 *
 * @param const char *path
 *   The path, or what is left of it.
 * @param char delimiter
 *   The character between two names.
 *
 * @return struct path_name
 *   The name.
 */
static struct path_name read_name(const char *path, char delimiter) {
  // strcspn() takes a text of delimiters.
  char delimiters[] = {delimiter, '\0'};
  struct path_name name = {.start = path, .length = strcspn(path, delimiters)};
  return name;
}

/**
 * Find the value of a member by its name.
 *
 * @param const struct json *object
 *   The object, or another node, which has no member.
 * @param const struct path_name *name
 *   The name.
 *
 * @return const struct json*
 *   The value of the first member with this name; NULL when there is none.
 */
static const struct json* find_member(const struct json *object, const struct path_name *name) {
  // The elements of an array have no names.
  if (object->type != JSON_OBJECT) {
    return NULL;
  }

  const struct json *member = object->first_child;
  while (member != NULL && !str_is_same_text(name->start, name->length, member->name)) {
    member = member->next;
  }
  return member;
}

/** {@inheritdoc} */
const struct json* json_find(const struct json *object, const char *name) {
  if (object == NULL || name == NULL) {
    return NULL;
  }

  size_t length = strlen(name);
  const struct path_name whole_name = {.start = name, .length = length};
  return find_member(object, &whole_name);
}

/** {@inheritdoc} */
const struct json* json_find_path(const struct json *node, const char *path, char delimiter) {
  if (node == NULL || path == NULL || delimiter == '\0') {
    return NULL;
  }

  struct path_name name = read_name(path, delimiter);
  const struct json *found = find_member(node, &name);

  // Another name follows when this one ends at a delimiter, and not at the end of the path.
  while (found != NULL && name.start[name.length] != '\0') {
    name = read_name(name.start + name.length + 1, delimiter);
    found = find_member(found, &name);
  }
  return found;
}

/** {@inheritdoc} */
const struct json* json_find_element(const struct json *array, size_t index) {
  if (json_type(array) != JSON_ARRAY) {
    return NULL;
  }

  const struct json *element = array->first_child;
  for (size_t i = 0; i < index && element != NULL; i++) {
    element = element->next;
  }
  return element;
}

/**
 * Find a node of one type by its path.
 *
 * @param const struct json *node
 *   The object where the path begins, or NULL.
 * @param const char *path
 *   The path, with points between its names.
 * @param enum json_type type
 *   The type.
 *
 * @return const struct json*
 *   The node; NULL when there is none, or it has another type.
 */
static const struct json* find_node_of_type(const struct json *node, const char *path, enum json_type type) {
  const struct json *found = json_find_path(node, path, '.');
  return (json_type(found) == type) ? found : NULL;
}

/** {@inheritdoc} */
const struct json* json_find_array(const struct json *node, const char *path) {
  return find_node_of_type(node, path, JSON_ARRAY);
}

/** {@inheritdoc} */
const struct json* json_find_object(const struct json *node, const char *path) {
  return find_node_of_type(node, path, JSON_OBJECT);
}
