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
 * @file json.h
 * @brief Read, build, search and write JSON.
 *
 * A JSON text becomes a tree of nodes. Each value is one node: a string, a number, true or
 * false, null, an array or an object. The children of an array are its elements. The
 * children of an object are the values of its members, and each of them has its key.
 *
 * What holds for all functions:
 *
 * - A node that isn't inside another one belongs to the caller, who frees it with
 *   json_destroy(). A node inside an array or an object belongs to that container.
 * - Every block comes from liballocator. So a text of json_encode() goes back with
 *   allocator_free(), and never with free().
 * - The library prints nothing. A function that fails says so with what it returns, and its
 *   comment names everything that it refuses.
 * - A function that only looks takes NULL too, and finds nothing there. So calls can stand
 *   behind each other, and one look at the last result is enough.
 *
 * @see https://www.rfc-editor.org/rfc/rfc8259
 *   RFC 8259, "The JavaScript Object Notation (JSON) Data Interchange Format", 2017.
 * @see https://ecma-international.org/publications-and-standards/standards/ecma-404/
 *   ECMA-404, "The JSON data interchange syntax", 3rd edition, 2026. The same grammar.
 * @see https://www.rfc-editor.org/rfc/rfc3629
 *   RFC 3629, "UTF-8, a transformation format of ISO 10646", 2003.
 */

#ifndef JSON_H
#define JSON_H

#include <stddef.h>

/**
 * How deep arrays and objects may lie inside each other in a JSON text. Each [
 * and each { on the way to a value is one level, also an empty one: [[]] has two.
 * RFC 8259 allows such a limit (section 9).
 *
 * json_decode() and json_encode() need some of the stack for each level. All 512 together take
 * about 40 KiB, and about 160 KiB when the library is built without optimization. The usual
 * stack has far more, and a thread with a small one needs at least that much.
 */
#define JSON_MAX_DEPTH 512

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
   * A number, which json_node_to_double() and json_node_to_int() read.
   */
  JSON_NUMBER,

  /**
   * An object. Its children are the values of its members, each with its key.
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
};

/**
 * One value of a tree. Its fields are for the library alone.
 */
struct json;

/**
 * The size of the reason in struct json_error, with its closing zero byte.
 */
#define JSON_REASON_SIZE 160

/**
 * The size of a text that is enough for json_error_text(), whatever the error.
 */
#define JSON_ERROR_TEXT_SIZE 256

/**
 * Why a JSON text or a file was refused, and where.
 */
struct json_error {

  /**
   * The line of the text, from 1. 0 when the reason has no place: there is no text or no
   * path, the memory is missing, or the file can't be read.
   *
   * @var size_t line.
   */
  size_t line;

  /**
   * The byte in that line, from 1. 0 when the line is 0. A letter with an accent
   * has two bytes or more in UTF-8.
   *
   * @var size_t column.
   */
  size_t column;

  /**
   * The reason without its place, such as "a comma or ] is expected here".
   *
   * @var char reason[JSON_REASON_SIZE].
   */
  char reason[JSON_REASON_SIZE];
};

/**
 * Read a JSON text into a tree.
 *
 * The text is one value, with white space around it or none: a space, a tab, a line feed
 * and a carriage return (RFC 8259, section 2). The same four characters may stand between
 * two parts of the text, and no other. A text without a value is refused, and so is one
 * that has more behind its value, or is nested deeper than JSON_MAX_DEPTH levels. A byte
 * order mark before the text, which some editors write, is refused too (section 8.1).
 *
 * The strings and the keys of the tree hold their real characters (RFC 8259,
 * section 7): \n becomes a line break, and \uXXXX becomes UTF-8 (RFC 3629, section
 * 3). A string that never closes, an escape that JSON doesn't have, half of a
 * surrogate pair and a control character that isn't escaped are refused. So
 * is \u0000, because a C text can't hold it.
 *
 * Nobody looks whether the bytes above 127 are UTF-8, as RFC 8259 asks for between
 * systems (section 8.1). They stay as they are.
 *
 * The decimal sign of a number is a point, whatever language the program has set.
 * A number that is too large for a double is refused. One that is too small becomes the
 * nearest double, or 0.
 *
 * A number is kept as a double. Whole numbers up to 2^53 (9007199254740992) on both sides
 * of 0 are exact, and a longer one can become its neighbor. So an id of that length belongs
 * in a string (RFC 8259, section 6).
 *
 * A name that stands twice in one object is no mistake in the grammar. Names should be
 * unique, and programs differ in what they do with a second one (RFC 8259, section 4).
 * Here both members stay in the tree, in the order of the text, and json_find_node() gives
 * the first one.
 *
 * @param const char *text
 *   The text.
 *
 * @return struct json*
 *   The tree, which json_destroy() frees. NULL when the text is NULL or refused, or
 *   when the memory is missing. json_decode_with_error() says which.
 */
struct json* json_decode(const char *text);

/**
 * Read a JSON text like json_decode(), and say why and where when it fails.
 *
 * @param const char *text
 *   The text.
 * @param struct json_error *error
 *   Receives the reason, only when the function gives NULL. It can be NULL.
 *
 * @return struct json*
 *   The tree, or NULL, as json_decode() gives it.
 */
struct json* json_decode_with_error(const char *text, struct json_error *error);

/**
 * Read a file into a tree.
 *
 * A file with a zero byte is refused, wherever the byte is: JSON has none, and a C
 * text would end there.
 *
 * A pipe is read to its end, so the call waits for the program that writes into it. There is
 * no limit to the size: a path such as /dev/zero, which has no end, takes all the memory. So
 * a program that opens a path that somebody else chose looks at the file first.
 *
 * @param const char *path
 *   The path of the file.
 *
 * @return struct json*
 *   The tree, which json_destroy() frees. NULL when the path is NULL, the file
 *   can't be read, it has a zero byte, json_decode() refuses its text, or the
 *   memory is missing. json_open_with_error() says which.
 */
struct json* json_open(const char *path);

/**
 * Read a file like json_open(), and say why and where when it fails.
 *
 * @param const char *path
 *   The path of the file.
 * @param struct json_error *error
 *   Receives the reason, only when the function gives NULL. It can be NULL. A file
 *   that can't be read has the system's reason, in the language that the program
 *   has set. A zero byte is a mistake with its place, like any other: the first
 *   mistake of the text is the reason.
 *
 * @return struct json*
 *   The tree, or NULL, as json_open() gives it.
 */
struct json* json_open_with_error(const char *path, struct json_error *error);

/**
 * Make one text of a reason and its place, for a message.
 *
 * It is for example "line 3, column 14: a comma or ] is expected here", or the
 * reason alone when it has no place.
 *
 * @param const struct json_error *error
 *   What json_decode_with_error() or json_open_with_error() wrote.
 * @param char *text
 *   Receives the text with its closing zero byte.
 * @param size_t size
 *   The number of bytes at text. JSON_ERROR_TEXT_SIZE is always enough.
 *
 * @return int
 *   0 when the whole text is written. 1 when there was room for its beginning only, which
 *   ends with a whole letter of UTF-8. 1 also when a pointer is NULL or size is 0, and
 *   nothing is written then.
 */
int json_error_text(const struct json_error *error, char *text, size_t size);

/**
 * Write a tree as a JSON text.
 *
 * In a string or a key, a quote, a backslash and each control character are
 * written as an escape. All other characters stay as they are, so a tree in
 * UTF-8 gives JSON in UTF-8. The decimal sign of a number is a point, whatever
 * language the program has set, and json_decode() reads the same number back, bit for bit.
 * That can take 17 digits: 0.5 is written as 0.5, and 0.1 as 0.10000000000000001.
 *
 * @param const struct json *node
 *   The root of the tree, or any node in it: the text has this node with what is in it, and
 *   without its key.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(). NULL with the reason in
 *   errno: ENOMEM when the memory is missing, and EINVAL when the node is NULL or arrays
 *   and objects lie deeper inside each other than JSON_MAX_DEPTH levels, because
 *   json_decode() couldn't read the text again.
 */
char* json_encode(const struct json *node);

/**
 * Write a tree to a file, and keep an earlier file when something fails.
 *
 * The text goes to "<path>.unfinished" first, and gets its name when it is complete. So the
 * program needs the right to create a file in this folder. The new file has the permissions
 * of the earlier one. A symbolic link at the path is replaced by the new file, and the file
 * that it leads to stays as it was.
 *
 * It waits until the text is on the disk, and then the name, which stands in its folder. So a
 * power cut leaves the earlier file or the new one, and after an answer of 0 the new one. The
 * folder has to be one that the program may read. That takes a few milliseconds for each file.
 * Who writes thousands of small files gives the text of json_encode() to
 * file_replace_contents() of libfile, with FILE_NOT_SYNCED.
 *
 * After a failure, file_error_text() of libfile gives the reason as a text for a message. The
 * unfinished file is deleted but in one case: when all is written and only the name can't be
 * given, it stays, so that nothing is lost. file_delete_draft() of libfile deletes it then.
 *
 * @param const struct json *node
 *   The root of the tree, or any node in it, as json_encode() takes it.
 * @param const char *path
 *   The path of the file.
 *
 * @return int
 *   0 when the whole text is in the file. 1 with the reason in errno, and an earlier file is
 *   as it was: the reason of json_encode(); EINVAL when the path is NULL, or leads to a pipe
 *   or a device; EWOULDBLOCK while another program or thread is saving to this path; or what
 *   the system said, such as ENOENT for a folder that isn't there, and ENOSPC for a full disk.
 *   There is one failure after which the new text is in its place: when the file has its name,
 *   and the folder can't be synced.
 */
int json_save(const struct json *node, const char *path);

/**
 * Create a string.
 *
 * @param const char *text
 *   Its characters, which the node copies.
 *
 * @return struct json*
 *   The node. NULL when the text is NULL or the memory is missing.
 */
struct json* json_string(const char *text);

/**
 * Create a number.
 *
 * A whole number above 2^53 (9007199254740992), on either side of 0, can become its
 * neighbor when C converts it to a double. So an id of that length belongs in a string.
 *
 * @param double number
 *   The number.
 *
 * @return struct json*
 *   The node. NULL when the number is NaN or infinite, because JSON has neither (RFC 8259,
 *   section 6), or when the memory is missing.
 */
struct json* json_number(double number);

/**
 * Create true or false.
 *
 * @param int value
 *   0 for false; any other number for true.
 *
 * @return struct json*
 *   The node. NULL when the memory is missing.
 */
struct json* json_bool(int value);

/**
 * Create a null.
 *
 * @return struct json*
 *   The node. NULL when the memory is missing.
 */
struct json* json_null(void);

/**
 * Create an array without elements.
 *
 * @return struct json*
 *   The node. NULL when the memory is missing.
 */
struct json* json_array(void);

/**
 * Create an object without members.
 *
 * @return struct json*
 *   The node. NULL when the memory is missing.
 */
struct json* json_object(void);

/**
 * Add an element to the end of an array.
 *
 * The call takes the child over, also when it refuses it: then the child is freed. So a new
 * node can stand in the call, and one look at the sum of all statuses is enough:
 *
 *   int failure_count = json_array_add(list, json_number(1));
 *   failure_count += json_array_add(list, json_string("two"));
 *
 * In one case the child is refused and not freed: when it is part of a tree already. It still
 * belongs to this tree, and json_detach() takes it out first. An array that is added to itself,
 * or a tree to an array inside of it, is this case too.
 *
 * Nobody looks at the depth here: json_encode() does.
 *
 * @param struct json *array
 *   The array.
 * @param struct json *child
 *   The element: any node that isn't inside another one.
 *
 * @return int
 *   0 on success. 1 when the child is refused, and the array is as it was then:
 *
 *   - It is freed when the array is NULL or another node.
 *   - It is NOT freed when it is part of a tree already.
 *   - There is nothing to free when it is NULL.
 */
int json_array_add(struct json *array, struct json *child);

/**
 * Add a member to the end of an object: a key with its value.
 *
 * The call takes the child over, also when it refuses it, as json_array_add() says it. Only a
 * child that is part of a tree already stays where it is:
 *
 *   int failure_count = json_object_add(person, "name", json_string("Ann"));
 *   failure_count += json_object_add(person, "age", json_number(30));
 *
 * Nobody looks whether the object has this key already, because that would take longer with
 * each member. Names should be unique, and programs differ in what they do with a second
 * one (RFC 8259, section 4). json_find_node() gives the first one, and json_encode() writes
 * both.
 *
 * Nobody looks at the depth here: json_encode() does.
 *
 * @param struct json *object
 *   The object.
 * @param const char *key
 *   The name of the member, which the object copies. It can be empty, and it can be the key
 *   that the child has kept from another object.
 * @param struct json *child
 *   The value: any node that isn't inside another one.
 *
 * @return int
 *   0 on success. 1 when the child is refused, and the object is as it was then:
 *
 *   - It is freed when the object is NULL or another node, the key is NULL, or the memory
 *     for the key is missing.
 *   - It is NOT freed when it is part of a tree already.
 *   - There is nothing to free when it is NULL.
 */
int json_object_add(struct json *object, const char *key, struct json *child);

/**
 * Take a node out of its array or its object, and give it back to the caller.
 *
 * What is in the node stays in it. It keeps its key too, until it is added somewhere or
 * destroyed. So this line moves a member to another object under the same name:
 *
 *   failure_count += json_object_add(other_object, json_key(member), json_detach(member));
 *
 * Ask for the next child before the call: afterwards the node has none beside it. This loop
 * moves all children to another array, because it asks for the first one each time:
 *
 *   while ((child = json_first_child(array)) != NULL) {
 *     failure_count += json_array_add(other_array, json_detach(child));
 *   }
 *
 * @param struct json *node
 *   The node. One that isn't inside another one stays as it is.
 *
 * @return struct json*
 *   The same node, which json_destroy() frees or another container takes; NULL for NULL.
 */
struct json* json_detach(struct json *node);

/**
 * Free a node with everything in it.
 *
 * A node inside an array or an object is taken out first, and the others there stay. In a
 * loop, json_next() has to be asked before the node is freed.
 *
 * It takes no more of the stack for a deep tree than for a flat one.
 *
 * @param struct json *node
 *   The node; nothing happens when it is NULL.
 */
void json_destroy(struct json *node);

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
 * Give the key of a member.
 *
 * @param const struct json *node
 *   The value of the member, as json_first_child() gives it, or NULL.
 *
 * @return const char*
 *   The key, which stays the node's: it is freed when the node is added somewhere else or
 *   destroyed. A node that json_detach() took out of an object still has it. NULL for an
 *   element of an array, and for a node that never was in an object.
 */
const char* json_key(const struct json *node);

/**
 * Give the first element of an array, or the value of the first member of an object.
 *
 * With json_next(), a loop goes through all of them:
 *
 *   double sum = 0.0;
 *   int failure_count = 0;
 *   for (struct json *child = json_first_child(list); child != NULL; child = json_next(child)) {
 *     double number = 0.0;
 *     failure_count += json_node_to_double(child, &number);
 *     sum += number;
 *   }
 *
 * The node that comes back may be changed, also when the container is const here, as with
 * strchr() (C11, section 7.24.5.2).
 *
 * @param const struct json *container
 *   The array or the object, or NULL.
 *
 * @return struct json*
 *   The child. NULL when there is none, or the node is no container.
 */
struct json* json_first_child(const struct json *container);

/**
 * Give the node that follows in the same array or object.
 *
 * @param const struct json *node
 *   The node, or NULL.
 *
 * @return struct json*
 *   The node behind it. NULL for the last one, and for a node that isn't inside another one.
 */
struct json* json_next(const struct json *node);

/**
 * Count the elements of an array, or the members of an object.
 *
 * What is inside one of them doesn't count. The function walks along all of them.
 *
 * @param const struct json *container
 *   The array or the object, or NULL.
 *
 * @return size_t
 *   Their number. 0 when there is none, or the node is no container.
 */
size_t json_count(const struct json *container);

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
 * @return struct json*
 *   The value, which stays in the tree. NULL when there is none, or a pointer is NULL.
 */
struct json* json_find_node(const struct json *node, const char *path, char delimiter);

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
 * @return struct json*
 *   The element, which stays in the array. NULL when the array has no such place, or the
 *   node isn't an array.
 */
struct json* json_find_node_by_index(const struct json *array, size_t index);

/**
 * Find an array by its path.
 *
 * @param const struct json *node
 *   The object where the path begins, or NULL.
 * @param const char *path
 *   The path, with points between its names, as json_find_node() reads it.
 *
 * @return struct json*
 *   The array, also an empty one. NULL when there is nothing, or something else.
 */
struct json* json_get_array(const struct json *node, const char *path);

/**
 * Find an object by its path.
 *
 * @param const struct json *node
 *   The object where the path begins, or NULL.
 * @param const char *path
 *   The path, with points between its names, as json_find_node() reads it.
 *
 * @return struct json*
 *   The object, also an empty one. NULL when there is nothing, or something else.
 */
struct json* json_get_object(const struct json *node, const char *path);

/**
 * Give the characters of a string.
 *
 * @param const struct json *node
 *   The node, such as json_find_node() returns it, or NULL.
 *
 * @return const char*
 *   The characters, which stay the node's. NULL when the node isn't a string.
 */
const char* json_node_to_text(const struct json *node);

/**
 * Read the number of a node, or refuse the node.
 *
 * @param const struct json *node
 *   The node, such as json_find_node() returns it, or NULL.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return int
 *   0 on success. 1 when a pointer is NULL, or the node isn't a number.
 */
int json_node_to_double(const struct json *node, double *value_out);

/**
 * Read the number of a node as an int, or refuse the node.
 *
 * A number with decimals, such as 2.75, is refused, and 3.0 gives 3. For another rounding,
 * read the number with json_node_to_double().
 *
 * @param const struct json *node
 *   The node, such as json_find_node() returns it, or NULL.
 * @param int *value_out
 *   Receives the number, on success only.
 *
 * @return int
 *   0 on success. 1 when a pointer is NULL, the node isn't a number, or no int is the same
 *   number.
 */
int json_node_to_int(const struct json *node, int *value_out);

/**
 * Read true or false from a node, or refuse the node.
 *
 * @param const struct json *node
 *   The node, such as json_find_node() returns it, or NULL.
 * @param int *value_out
 *   Receives 1 for true and 0 for false, on success only.
 *
 * @return int
 *   0 on success. 1 when a pointer is NULL, or the node is neither true nor false.
 */
int json_node_to_bool(const struct json *node, int *value_out);

#endif // JSON_H
