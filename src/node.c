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

#include <stdbool.h>
#include <stddef.h>
#include <allocator.h>
#include <str_copy.h>
#include "node.h"
#include "number_block.h"

/**
 * Create a node without a value.
 *
 * @param enum json_type type
 *   The type.
 *
 * @return struct json*
 *   The node: an empty string, 0, false, null, or a container without children. NULL when
 *   there is not enough memory.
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
  char *copy = str_copy_text(text);
  return json_internal_create_string(copy);
}

/** {@inheritdoc} */
struct json* json_number(double number) {
  struct json *node = create_node(JSON_NUMBER);
  if (node != NULL) {
    node->number = number;
  }
  return node;
}

/** {@inheritdoc} */
struct json* json_bool(bool value) {
  struct json *node = create_node(JSON_BOOLEAN);
  if (node != NULL) {
    node->number = value ? 1.0 : 0.0;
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
 * @return bool
 *   True when it does.
 */
static bool is_in_tree(const struct json *container, const struct json *root) {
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
 * @return bool
 *   True when it is in a container, or when this container is in its own tree.
 */
static bool is_part_of_tree(const struct json *child, const struct json *container) {
  return child->container != NULL || is_in_tree(container, child);
}

/**
 * Let a container remember why it could not take a child, for the one who writes the tree.
 *
 * @param struct json *container
 *   The array or the object.
 * @param enum json_status refusal
 *   The reason. An earlier one stays, and JSON_OK changes nothing.
 */
static void remember_refusal(struct json *container, enum json_status refusal) {
  if (container->refusal == JSON_OK) {
    container->refusal = refusal;
  }
}

/** {@inheritdoc} */
void json_internal_remember_refusal(struct json *object, enum json_status refusal) {
  if (json_type(object) == JSON_OBJECT) {
    remember_refusal(object, refusal);
  }
}

/**
 * Look whether a node can become a child.
 *
 * @param const struct json *child
 *   The node, or NULL.
 * @param const struct json *container
 *   The array or the object that it should go into, or NULL.
 *
 * @return enum json_status
 *   JSON_OK when it can. JSON_NO_MEMORY for NULL, because that is what a create function gives
 *   without memory, and JSON_BAD_ARGUMENT for a node that is part of a tree already.
 */
static enum json_status look_at_child(const struct json *child, const struct json *container) {
  if (child == NULL) {
    return JSON_NO_MEMORY;
  }
  return is_part_of_tree(child, container) ? JSON_BAD_ARGUMENT : JSON_OK;
}

/**
 * Take a child over for a container, or let the container remember why not.
 *
 * @param struct json *container
 *   The array or the object, or NULL.
 * @param enum json_type type
 *   The type that the container must have.
 * @param struct json *child
 *   The child, or NULL. It is freed when it could become a child, and the container is no
 *   container of this type.
 *
 * @return enum json_status
 *   JSON_OK when the child may be linked to the container. Otherwise why not.
 */
static enum json_status take_over(struct json *container, enum json_type type, struct json *child) {
  enum json_status status = look_at_child(child, container);
  if (json_type(container) == type) {
    remember_refusal(container, status);
    return status;
  }

  // Another node has no place for a reason. A child that is part of a tree stays there.
  if (status == JSON_OK) {
    json_destroy(&child);
  }
  return JSON_WRONG_TYPE;
}

/** {@inheritdoc} */
void json_array_add(struct json *array, struct json *child) {
  if (take_over(array, JSON_ARRAY, child) == JSON_OK) {
    json_internal_append_child(array, child);
  }
}

/** {@inheritdoc} */
void json_object_add(struct json *object, const char *name, struct json *child) {
  if (take_over(object, JSON_OBJECT, child) != JSON_OK) {
    return;
  }

  child->name = str_copy_text(name);
  if (child->name == NULL) {
    enum json_status refusal = (name == NULL) ? JSON_BAD_ARGUMENT : JSON_NO_MEMORY;
    remember_refusal(object, refusal);
    json_destroy(&child);
    return;
  }
  json_internal_append_child(object, child);
}

/**
 * Take a node out of its container. The others there stay.
 *
 * @param const struct json *node
 *   The node, which is in a container, and is freed next. So it may still lead to the others.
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
  if (node->type == JSON_NUMBERS) {
    json_internal_free_numbers(node);
  }
  allocator_free(node->text);
  allocator_free(node->name);
  allocator_free(node);
}

/** {@inheritdoc} */
void json_destroy(struct json **node) {
  if (node == NULL || *node == NULL) {
    return;
  }

  struct json *current = *node;
  *node = NULL;
  if (current->container != NULL) {
    close_gap(current);
    current->container = NULL;
    current->next = NULL;
  }

  // One loop frees all nodes. A call for each level would take a stack frame each, and a
  // deep tree would use up the stack.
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
