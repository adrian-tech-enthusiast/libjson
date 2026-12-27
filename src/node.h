/**
 * @file node.h
 * @brief What the files of the library share about the nodes of a tree.
 */

#ifndef NODE_H
#define NODE_H

#include "../include/json.h"

/**
 * Tell whether a node holds other nodes: an array, an object, or a member of an object.
 *
 * @param const struct json *node
 *   The node.
 *
 * @return int
 *   1 when it does; otherwise 0.
 */
int json_is_container(const struct json *node);

/**
 * Create a node for a string, a number or a boolean, or free its value.
 *
 * @param enum json_type type
 *   The type of the node.
 * @param void *value
 *   The value, one block of liballocator. NULL when the memory for it was missing.
 *
 * @return struct json*
 *   The node, which owns the value. NULL when the memory is missing, and the value is
 *   freed then.
 */
struct json *json_create_with_value(enum json_type type, void *value);

/**
 * Create an array, an object or a member around other nodes, or free them.
 *
 * @param enum json_type type
 *   The type of the node.
 * @param struct json *content
 *   The first of the nodes that go into it. NULL when they couldn't be made.
 *
 * @return struct json*
 *   The node, which owns the content. NULL when the memory is missing, and the content is
 *   freed then.
 */
struct json *json_create_around(enum json_type type, struct json *content);

#endif // NODE_H
