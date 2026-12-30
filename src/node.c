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
 * @file node.c
 * @brief Create nodes, put them into each other, and free them.
 */

#include <math.h>
#include <allocator.h>
#include <strutils.h>
#include "node.h"

/**
 * Create a node without a value.
 *
 * @param enum json_type type
 *   The type.
 *
 * @return struct json*
 *   The node: an empty string, 0, false, null, or a container without children. NULL when
 *   the memory is missing.
 */
static struct json* create_node(enum json_type type) {
  struct json *node = allocator_allocate_zeroed(1, sizeof(*node));
  if (node != NULL) {
    node->type = type;
  }
  return node;
}

/** {@inheritdoc} */
struct json* json_internal_create_string(char *text) {
  if (text == NULL) {
    return NULL;
  }

  struct json *node = create_node(JSON_STRING);
  if (node == NULL) {
    allocator_free(text);
    return NULL;
  }
  node->text = text;
  return node;
}

/** {@inheritdoc} */
struct json* json_string(const char *text) {
  char *copy = st_copy_string(text);
  return json_internal_create_string(copy);
}

/** {@inheritdoc} */
struct json* json_number(double number) {
  if (!isfinite(number)) {
    return NULL;
  }

  struct json *node = create_node(JSON_NUMBER);
  if (node != NULL) {
    node->number = number;
  }
  return node;
}

/** {@inheritdoc} */
struct json* json_bool(int value) {
  struct json *node = create_node(JSON_BOOLEAN);
  if (node != NULL) {
    node->is_true = (value != 0);
  }
  return node;
}

/** {@inheritdoc} */
struct json* json_null(void) {
  return create_node(JSON_NULL);
}

/** {@inheritdoc} */
struct json* json_array(void) {
  return create_node(JSON_ARRAY);
}

/** {@inheritdoc} */
struct json* json_object(void) {
  return create_node(JSON_OBJECT);
}

/** {@inheritdoc} */
void json_internal_append_child(struct json *container, struct json *child) {
  struct json *last_child = container->last_child;
  if (last_child == NULL) {
    container->first_child = child;
  } else {
    last_child->next = child;
  }
  child->previous = last_child;
  child->container = container;
  container->last_child = child;
}

/**
 * Tell whether a container stands in the tree under a node. The node itself does too.
 *
 * @param const struct json *container
 *   The container, or NULL.
 * @param const struct json *root
 *   The node.
 *
 * @return int
 *   1 when it does; otherwise 0.
 */
static int is_in_tree(const struct json *container, const struct json *root) {
  // Only a node with children can hold another one. So nobody walks up for a new node.
  if (root->first_child == NULL) {
    return container == root;
  }

  const struct json *current = container;
  while (current != NULL && current != root) {
    current = current->container;
  }
  return current == root;
}

/**
 * Tell whether a node is part of a tree already, so that it can't become a child.
 *
 * @param const struct json *child
 *   The node.
 * @param const struct json *container
 *   The array or the object that it should go into, or NULL.
 *
 * @return int
 *   1 when it is in a container, or when this container is in its own tree; otherwise 0.
 */
static int is_part_of_tree(const struct json *child, const struct json *container) {
  return child->container != NULL || is_in_tree(container, child);
}

/**
 * Give a node another key, and free the one that it has.
 *
 * @param struct json *node
 *   The node.
 * @param char *key
 *   The key, a block of its own that the node takes. NULL for an element of an array.
 */
static void replace_key(struct json *node, char *key) {
  allocator_free(node->key);
  node->key = key;
}

/** {@inheritdoc} */
int json_array_add(struct json *array, struct json *child) {
  // This comes first, because every other child that is refused is freed.
  if (child == NULL || is_part_of_tree(child, array)) {
    return 1;
  }
  if (json_type(array) != JSON_ARRAY) {
    json_destroy(child);
    return 1;
  }

  replace_key(child, NULL);
  json_internal_append_child(array, child);
  return 0;
}

/** {@inheritdoc} */
int json_object_add(struct json *object, const char *key, struct json *child) {
  // This comes first, as in json_array_add().
  if (child == NULL || is_part_of_tree(child, object)) {
    return 1;
  }
  char *key_copy = NULL;
  if (json_type(object) == JSON_OBJECT) {
    key_copy = st_copy_string(key);
  }
  if (key_copy == NULL) {
    json_destroy(child);
    return 1;
  }

  // The key can be the one that the child has kept, so it is copied before that one is freed.
  replace_key(child, key_copy);
  json_internal_append_child(object, child);
  return 0;
}

/**
 * Close the gap that a node leaves in its container.
 *
 * @param const struct json *node
 *   The node, which is in a container.
 */
static void close_gap(const struct json *node) {
  if (node->previous == NULL) {
    node->container->first_child = node->next;
  } else {
    node->previous->next = node->next;
  }
  if (node->next == NULL) {
    node->container->last_child = node->previous;
  } else {
    node->next->previous = node->previous;
  }
}

/** {@inheritdoc} */
struct json* json_detach(struct json *node) {
  if (node == NULL || node->container == NULL) {
    return node;
  }

  close_gap(node);
  node->container = NULL;
  node->previous = NULL;
  node->next = NULL;
  return node;
}

/**
 * Take all children away from a node.
 *
 * @param struct json *node
 *   The node, which is freed next. Its first_child is NULL afterwards. Its last_child still
 *   leads to a child, and the children still know the node.
 *
 * @return struct json*
 *   The first child, which leads to the others; NULL when there is none.
 */
static struct json* take_children(struct json *node) {
  struct json *first_child = node->first_child;
  node->first_child = NULL;
  return first_child;
}

/**
 * Free one node, and nothing that is in it or beside it.
 *
 * @param struct json *node
 *   The node.
 */
static void free_node(struct json *node) {
  allocator_free(node->text);
  allocator_free(node->key);
  allocator_free(node);
}

/** {@inheritdoc} */
void json_destroy(struct json *node) {
  // One loop frees all nodes. A call for each level would take a stack frame each, and a
  // deep tree would use up the stack.
  struct json *current = json_detach(node);
  while (current != NULL) {
    struct json *following = take_children(current);
    if (following == NULL) {
      // Behind the last child comes the container, which has no children any more.
      following = (current->next != NULL) ? current->next : current->container;
      free_node(current);
    }
    current = following;
  }
}
