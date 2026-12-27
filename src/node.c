/**
 * @file node.c
 * @brief Create and free the nodes of a tree.
 */

#include <allocator.h>
#include "node.h"

/** {@inheritdoc} */
int json_is_container(const struct json *node) {
  return node->type == JSON_ARRAY || node->type == JSON_OBJECT;
}

/** {@inheritdoc} */
struct json *json_create(enum json_type type, void *value) {
  struct json *node = allocator_allocate(1, sizeof(*node));
  if (node == NULL) {
    return NULL;
  }

  node->next = NULL;
  node->prev = NULL;
  node->type = type;
  node->key = NULL;
  node->value = value;
  node->last_child = NULL;
  return node;
}

/** {@inheritdoc} */
struct json *json_create_with_value(enum json_type type, void *value) {
  if (value == NULL) {
    return NULL;
  }

  struct json *node = json_create(type, value);
  if (node == NULL) {
    allocator_free(value);
  }
  return node;
}

/** {@inheritdoc} */
struct json *json_create_around(enum json_type type, struct json *content) {
  if (content == NULL) {
    return NULL;
  }

  struct json *node = json_create(type, content);
  if (node == NULL) {
    json_destroy(content);
  }
  return node;
}

/**
 * Move the children of a node into the chain of its siblings, right behind it.
 *
 * It walks along the children to find the last one. So json_destroy() visits each node
 * twice at most, however deep the tree is.
 *
 * @param struct json *container
 *   The array or the object. It has no children afterwards.
 */
static void move_children_behind(struct json *container) {
  struct json *first_child = container->value;
  if (first_child == NULL) {
    return;
  }

  struct json *last_child = first_child;
  while (last_child->next != NULL) {
    last_child = last_child->next;
  }
  last_child->next = container->next;
  container->next = first_child;
  container->value = NULL;
}

/**
 * Free the value of a node. Children aren't freed yet: they move behind the node.
 *
 * @param struct json *node
 *   The node.
 */
static void release_value(struct json *node) {
  if (json_is_container(node)) {
    move_children_behind(node);
  } else {
    allocator_free(node->value);
  }
}

/** {@inheritdoc} */
void json_destroy(struct json *object) {
  // One loop frees all nodes. A call for each sibling or for each level would take a stack
  // frame each, and a long or a deep tree would use up the stack.
  struct json *current = object;
  while (current != NULL) {
    release_value(current);
    struct json *next_node = current->next;
    allocator_free(current->key);
    allocator_free(current);
    current = next_node;
  }
}

/** {@inheritdoc} */
void json_destroy_multiple(struct json **items, int size) {
  if (items == NULL) {
    return;
  }

  for (int i = 0; i < size; i++) {
    json_destroy(items[i]);
    items[i] = NULL;
  }
}
