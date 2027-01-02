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
 * @file json_tree.h
 * @brief The tree of a JSON value: make its nodes, put them together, walk through them and read
 *   what one holds.
 *
 * A tree is built without a question after each step. Each function takes a NULL, and a container
 * remembers the first child that it could not take. json_encode() and json_save() refuse such a
 * tree, and say why:
 *
 *   struct json *list = json_array();
 *   json_array_add(list, json_number(1));
 *   json_array_add(list, json_string("two"));
 *   char *text = json_encode(list, &error);
 */

#ifndef JSON_TREE_H
#define JSON_TREE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "json_status_codes.h"

/**
 * The limit that takes everything: a file of every size for json_open(), and a text of every
 * length for json_read_text(). A limit of 0 is refused, so this name has to be written.
 */
#define JSON_NO_LIMIT SIZE_MAX

/**
 * The largest count or size that is read and added: 2^53 - 1. A double holds every whole number up
 * to it, and above it only some of them, so a larger one is refused with JSON_TOO_LARGE.
 */
#define JSON_LARGEST_WHOLE UINT64_C(9007199254740991)

/**
 * What a node is.
 */
enum json_type {

  /**
   * No node at all: what json_type() gives for NULL.
   */
  JSON_NONE = 0,

  /**
   * A text, which json_node_to_text() reads.
   */
  JSON_STRING,

  /**
   * A number, which json_node_to_double(), json_node_to_int() and json_node_to_size() read.
   */
  JSON_NUMBER,

  /**
   * An object. Its children are the values of its members, each with its name.
   */
  JSON_OBJECT,

  /**
   * An array. Its children are its elements.
   */
  JSON_ARRAY,

  /**
   * True or false, which json_node_to_bool() reads.
   */
  JSON_BOOLEAN,

  /**
   * The word null. That is a node, and not the pointer NULL.
   */
  JSON_NULL,

  /**
   * An array of numbers in one block, which json_numbers() makes and json_node_to_numbers()
   * reads. It has no child nodes. json_encode() writes it as an array, and a text that
   * json_decode() reads never gives one: its arrays are JSON_ARRAY, so what was written as this
   * type comes back as JSON_ARRAY, with a node for each number. A node takes 72 bytes there, and
   * a number in the block takes 8.
   */
  JSON_NUMBERS,
};

/**
 * One value of a tree. Its fields are for the library alone.
 */
struct json;

/**
 * Create a string.
 *
 * @param const char *text
 *   Its characters, which the node copies.
 *
 * @return struct json*
 *   The node. NULL when the text is NULL or there is not enough memory.
 */
struct json* json_string(const char *text);

/**
 * Create a number.
 *
 * A whole number above 2^53 (9007199254740992), on either side of 0, can become its neighbor when
 * C converts it to a double. So an id of that length belongs in a string.
 *
 * A number that is NaN or infinite gets its node too. JSON has neither (RFC 8259, section 6), so
 * json_encode() and json_save() refuse the tree then, with JSON_NOT_FINITE and the name of the
 * member. So the one who writes a file learns which number has run away.
 *
 * @param double number
 *   The number.
 *
 * @return struct json*
 *   The node. NULL when there is not enough memory.
 */
struct json* json_number(double number);

/**
 * Create true or false.
 *
 * @param bool value
 *   The value.
 *
 * @return struct json*
 *   The node. NULL when there is not enough memory.
 */
struct json* json_bool(bool value);

/**
 * Create a null.
 *
 * @return struct json*
 *   The node. NULL when there is not enough memory.
 */
struct json* json_null(void);

/**
 * Create an array without elements.
 *
 * @return struct json*
 *   The node. NULL when there is not enough memory.
 */
struct json* json_array(void);

/**
 * Create an object without members.
 *
 * @return struct json*
 *   The node. NULL when there is not enough memory.
 */
struct json* json_object(void);

/**
 * Create an array of numbers in one block.
 *
 * A node of its own for each number takes nine times the room of the number. This node takes the
 * room of the numbers and of one node, so it is for the weights of a model and other long lists.
 * A number that is NaN or infinite is kept, as json_number() keeps it.
 *
 * @param const double *numbers
 *   The numbers, which the node copies. With a count of 0, it may be NULL.
 * @param size_t count
 *   How many there are.
 *
 * @return struct json*
 *   The node. NULL when the numbers are NULL with a count above 0, or there is not enough memory.
 */
struct json* json_numbers(const double *numbers, size_t count);

/**
 * Add an element to the end of an array.
 *
 * The array takes the child over in every case but one, so a new node can stand in the call. A
 * child that it can't take is freed, and the array remembers the first reason:
 *
 * - JSON_NO_MEMORY for a child that is NULL, because that is what a create function gives without
 *   memory.
 * - JSON_BAD_ARGUMENT for a child that is inside an array or an object already. That is the one
 *   case: it stays where it is, and isn't freed. An array that is added to itself, or a tree to an
 *   array inside of it, is this case too.
 *
 * Nobody looks at the depth here: json_encode() does.
 *
 * @param struct json *array
 *   The array. With NULL or another node, the child is freed and nothing else happens.
 * @param struct json *child
 *   The element: any node that isn't inside another one.
 */
void json_array_add(struct json *array, struct json *child);

/**
 * Add a member to the end of an object: a name with its value.
 *
 * The object takes the child over as json_array_add() says it, and remembers the first child that
 * it could not take. json_members.h has a call for each kind of value, which needs no node of the
 * caller.
 *
 * Nobody looks whether the object has this name already, because that would take longer with each
 * member. Names should be unique, and programs differ in what they do with a second one (RFC 8259,
 * section 4). json_find() gives the first one, json_encode() writes both, and json_check_members()
 * refuses the second.
 *
 * @param struct json *object
 *   The object. With NULL or another node, the child is freed and nothing else happens.
 * @param const char *name
 *   The name of the member, which the object copies. It can be empty. With NULL, the child is
 *   freed, and the object remembers JSON_BAD_ARGUMENT.
 * @param struct json *child
 *   The value: any node that isn't inside another one.
 */
void json_object_add(struct json *object, const char *name, struct json *child);

/**
 * Free a node with everything in it, and set the caller's pointer to NULL.
 *
 * A node inside an array or an object is taken out first, and the others there stay.
 *
 * It takes no more of the stack for a deep tree than for a flat one.
 *
 * @param struct json **node
 *   The address of the pointer to the node. NULL is allowed, and so is a pointer that is NULL:
 *   nothing happens then.
 */
void json_destroy(struct json **node);

/**
 * Tell what a node is.
 *
 * @param const struct json *node
 *   The node, or NULL.
 *
 * @return enum json_type
 *   Its type. JSON_NONE, which is 0, for NULL.
 */
enum json_type json_type(const struct json *node);

/**
 * Give the name of a member, as RFC 8259 calls the text in front of its value.
 *
 * @param const struct json *node
 *   The value of the member, as json_first_child() gives it, or NULL.
 *
 * @return const char*
 *   The name, which stays the node's. NULL for an element of an array, and for a node that never
 *   was in an object.
 */
const char* json_name(const struct json *node);

/**
 * Give the first element of an array, or the value of the first member of an object.
 *
 * With json_next(), a loop goes through all of them:
 *
 *   const struct json *child = json_first_child(list);
 *   while (child != NULL) {
 *     ...
 *     child = json_next(child);
 *   }
 *
 * @param const struct json *container
 *   The array or the object, or NULL.
 *
 * @return const struct json*
 *   The child. NULL when there is none, or the node is no array and no object. A node of
 *   JSON_NUMBERS has no child nodes.
 */
const struct json* json_first_child(const struct json *container);

/**
 * Give the node that follows in the same array or object.
 *
 * @param const struct json *node
 *   The node, or NULL.
 *
 * @return const struct json*
 *   The node behind it. NULL for the last one, and for a node that isn't inside another one.
 */
const struct json* json_next(const struct json *node);

/**
 * Count the elements of an array, the members of an object, or the numbers of a node of
 * JSON_NUMBERS.
 *
 * What is inside one of them doesn't count. For an array and an object, the function walks along
 * all of them.
 *
 * @param const struct json *container
 *   The node, or NULL.
 *
 * @return size_t
 *   Their number. 0 when there is none, and for every other node: json_type() tells an empty array
 *   from a node that holds nothing.
 */
size_t json_count(const struct json *container);

/**
 * Give the characters of a string.
 *
 * @param const struct json *node
 *   The node, or NULL.
 *
 * @return const char*
 *   The characters, which stay the node's. NULL when the node isn't a string.
 */
const char* json_node_to_text(const struct json *node);

/**
 * Read the number of a node.
 *
 * A tree that json_decode() made never gives a number that isn't finite, because JSON has no text
 * for one. A tree that a program built can: json_number() takes every double, and only writing
 * refuses the tree. So the number can be NaN with JSON_OK there.
 *
 * @param const struct json *node
 *   The node.
 * @param double *value_out
 *   Receives the number, and NaN when the answer isn't JSON_OK.
 *
 * @return enum json_status
 *   JSON_OK for a number. JSON_WRONG_TYPE when the node is something else, and JSON_BAD_ARGUMENT
 *   when a pointer is NULL.
 */
enum json_status json_node_to_double(const struct json *node, double *value_out);

/**
 * Read the number of a node as an int.
 *
 * A number with decimals, such as 2.75, is refused, and 3.0 gives 3. For another rounding, read
 * the number with json_node_to_double().
 *
 * @param const struct json *node
 *   The node.
 * @param int *value_out
 *   Receives the number, and INT_MIN when the answer isn't JSON_OK.
 *
 * @return enum json_status
 *   JSON_OK for a whole number that an int holds. JSON_WRONG_TYPE when the node is no number,
 *   JSON_NOT_WHOLE for a number with decimals, JSON_TOO_SMALL and JSON_TOO_LARGE for one that no
 *   int holds, and JSON_BAD_ARGUMENT when a pointer is NULL.
 */
enum json_status json_node_to_int(const struct json *node, int *value_out);

/**
 * Read the number of a node as a count or a size.
 *
 * It is json_node_to_int() for a number that isn't below 0, and it takes larger ones. For a member
 * of an object with limits of its own, there is json_read_size().
 *
 * @param const struct json *node
 *   The node.
 * @param size_t *value_out
 *   Receives the number, and SIZE_MAX when the answer isn't JSON_OK.
 *
 * @return enum json_status
 *   JSON_OK for a whole number from 0 to JSON_LARGEST_WHOLE, and to SIZE_MAX where that is less.
 *   JSON_WRONG_TYPE when the node is no number, JSON_NOT_WHOLE for a number with decimals,
 *   JSON_TOO_SMALL for one below 0, JSON_TOO_LARGE for one above the largest, and JSON_BAD_ARGUMENT
 *   when a pointer is NULL.
 */
enum json_status json_node_to_size(const struct json *node, size_t *value_out);

/**
 * Read true or false from a node.
 *
 * @param const struct json *node
 *   The node.
 * @param bool *value_out
 *   Receives the value, and false when the answer isn't JSON_OK.
 *
 * @return enum json_status
 *   JSON_OK for true or false. JSON_WRONG_TYPE when the node is something else, and
 *   JSON_BAD_ARGUMENT when a pointer is NULL.
 */
enum json_status json_node_to_bool(const struct json *node, bool *value_out);

/**
 * Give the numbers of a node of JSON_NUMBERS.
 *
 * @param const struct json *node
 *   The node, or NULL.
 *
 * @return const double*
 *   The numbers, as many as json_count() says, which stay the node's. NULL when the node is
 *   something else, and for a node without numbers.
 */
const double* json_node_to_numbers(const struct json *node);

#endif // JSON_TREE_H
