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
 * @file json_members.h
 * @brief Read and add the members of an object with one call each, and refuse the members that a
 *   program doesn't know.
 *
 * A program that reads settings asks the same questions for each member: is it there, is it a
 * number, is it a whole one, is it large enough? Each call here asks them, and its status names
 * the first answer that is wrong, in this order:
 *
 * 1. JSON_MEMBER_MISSING: the object has no member with the name.
 * 2. JSON_WRONG_TYPE: the member is something else, such as a text where a number is read.
 * 3. JSON_NOT_WHOLE: the number has decimals, or is NaN, where a whole one is read.
 * 4. JSON_TOO_SMALL: the number is below the least value, or the text is shorter than its least
 *    length.
 * 5. JSON_TOO_LARGE: the number is above the largest value, or the text is longer than its
 *    greatest length.
 *
 * The reason of the error says it in a sentence with the name: the member "port" is above 65535.
 * A program with sentences of its own writes them from the status.
 *
 * What holds for each call that reads:
 *
 * - The place of the caller gets its value only with JSON_OK. After every other answer a double
 *   is NaN, an int is INT_MIN, a size is SIZE_MAX, a pointer is NULL, and a yes or no is false. A
 *   member that may be missing gets its usual value after JSON_MEMBER_MISSING.
 * - The two calls that read a list are the exception: after a refusal the list of the caller is as
 *   before.
 * - With two members of one name, the first one is read. json_check_members() refuses the second.
 * - JSON_BAD_ARGUMENT is for a pointer that is NULL, and for a least value above the largest one.
 *   The error may be NULL.
 * - A node that is no object is JSON_WRONG_TYPE, with a reason that says so. It comes from the
 *   file, so it is no mistake of the call.
 */

#ifndef JSON_MEMBERS_H
#define JSON_MEMBERS_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include "json_status_codes.h"
#include "json_tree.h"

/**
 * The largest whole number that is read and added: 2^53 - 1. A double holds every whole number up
 * to it, and above it only some of them, so a larger one is refused with JSON_TOO_LARGE.
 */
#define JSON_LARGEST_WHOLE UINT64_C(9007199254740991)

/**
 * Check that an object has only members that the program knows, and none of them twice.
 *
 * A typing mistake in a name, such as "tresholds", is a refusal then, and not a silent usual
 * value. The members are looked at in the order of the file, and the first wrong one is the
 * answer. Whether a member is there, the call that reads it tells.
 *
 * @param const struct json *object
 *   The object.
 * @param const char *const *names
 *   The names that the program knows, name_count of them. With a count of 0, it may be NULL.
 * @param const struct json **wrong_out
 *   Receives the member that is wrong, and NULL when there is none. json_name() gives its name, for
 *   a sentence of the program's own. It may be NULL.
 * @param size_t name_count
 *   How many names there are. With 0, every member is unknown.
 * @param struct json_error *error
 *   Receives the reason, with the name of the member. It may be NULL.
 *
 * @return enum json_status
 *   JSON_OK when each member has a name of the list, and no name stands twice.
 *   JSON_MEMBER_UNKNOWN for a member with another name, and JSON_MEMBER_TWICE for the second one
 *   with a name. JSON_WRONG_TYPE for a node that is no object, and JSON_BAD_ARGUMENT for an object,
 *   a list or a name in the list that is NULL.
 */
enum json_status json_check_members(const struct json *object, const char *const *names, const struct json **wrong_out, size_t name_count, struct json_error *error);

/**
 * Read a member that is a number between two values.
 *
 * @param const struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member.
 * @param double minimum
 *   The least value that is taken. -INFINITY takes every number.
 * @param double maximum
 *   The largest value that is taken. INFINITY takes every number.
 * @param double *value_out
 *   Receives the number.
 * @param struct json_error *error
 *   Receives the reason.
 *
 * @return enum json_status
 *   JSON_OK for a number from minimum to maximum, both included. Otherwise as the top of this file
 *   says. A limit that is NaN is JSON_BAD_ARGUMENT. A member that is NaN is JSON_NOT_FINITE: only
 *   a tree that a program built can have one.
 */
enum json_status json_read_double(const struct json *object, const char *name, double minimum, double maximum, double *value_out, struct json_error *error);

/**
 * Read a member that is a whole number between two values, as an int.
 *
 * A number with decimals, such as 2.75, is refused, and 3.0 gives 3.
 *
 * @param const struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member.
 * @param int minimum
 *   The least value that is taken. INT_MIN takes every int.
 * @param int maximum
 *   The largest value that is taken. INT_MAX takes every int.
 * @param int *value_out
 *   Receives the number.
 * @param struct json_error *error
 *   Receives the reason.
 *
 * @return enum json_status
 *   JSON_OK for a whole number from minimum to maximum, both included. Otherwise as the top of
 *   this file says.
 */
enum json_status json_read_int(const struct json *object, const char *name, int minimum, int maximum, int *value_out, struct json_error *error);

/**
 * Read a member that is a count or a size between two values.
 *
 * A number with decimals is refused. A number below 0 is below every least value, so it is
 * JSON_TOO_SMALL. One above JSON_LARGEST_WHOLE is JSON_TOO_LARGE, whatever the largest value of
 * the call.
 *
 * @param const struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member.
 * @param size_t minimum
 *   The least value that is taken, such as 1 for a count that may not be 0.
 * @param size_t maximum
 *   The largest value that is taken. SIZE_MAX takes every number up to JSON_LARGEST_WHOLE.
 * @param size_t *value_out
 *   Receives the number.
 * @param struct json_error *error
 *   Receives the reason.
 *
 * @return enum json_status
 *   JSON_OK for a whole number from minimum to maximum, both included. Otherwise as the top of
 *   this file says.
 */
enum json_status json_read_size(const struct json *object, const char *name, size_t minimum, size_t maximum, size_t *value_out, struct json_error *error);

/**
 * Read a member that is a text with a length between two values.
 *
 * @param const struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member.
 * @param size_t min_length
 *   The least number of bytes that the text has: 1 refuses an empty text, and 0 takes it.
 * @param size_t max_length
 *   The greatest number of bytes that the text has. JSON_NO_LIMIT takes every text, and 0 is
 *   refused.
 * @param const char **text_out
 *   Receives the characters, which stay the tree's.
 * @param struct json_error *error
 *   Receives the reason.
 *
 * @return enum json_status
 *   JSON_OK for a text whose length is from min_length to max_length. Otherwise as the top of this
 *   file says. A max_length of 0 is JSON_BAD_ARGUMENT.
 */
enum json_status json_read_text(const struct json *object, const char *name, size_t min_length, size_t max_length, const char **text_out, struct json_error *error);

/**
 * Read a member that is true or false.
 *
 * @param const struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member.
 * @param bool *value_out
 *   Receives the value.
 * @param struct json_error *error
 *   Receives the reason.
 *
 * @return enum json_status
 *   JSON_OK for true or false. Otherwise as the top of this file says.
 */
enum json_status json_read_bool(const struct json *object, const char *name, bool *value_out, struct json_error *error);

/**
 * Read a member that is an array.
 *
 * A list that json_add_numbers() added is refused with JSON_WRONG_TYPE: it is one node without
 * children, so json_first_child() would find nothing in it. json_read_numbers() reads it. After
 * json_encode() and json_decode() it is an array like every other.
 *
 * @param const struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member.
 * @param const struct json **array_out
 *   Receives the array, also an empty one, which stays in the tree.
 * @param struct json_error *error
 *   Receives the reason.
 *
 * @return enum json_status
 *   JSON_OK for an array. Otherwise as the top of this file says.
 */
enum json_status json_read_array(const struct json *object, const char *name, const struct json **array_out, struct json_error *error);

/**
 * Read a member that is an object.
 *
 * @param const struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member.
 * @param const struct json **object_out
 *   Receives the object, also an empty one, which stays in the tree.
 * @param struct json_error *error
 *   Receives the reason.
 *
 * @return enum json_status
 *   JSON_OK for an object. Otherwise as the top of this file says.
 */
enum json_status json_read_object(const struct json *object, const char *name, const struct json **object_out, struct json_error *error);

/**
 * Read a member that is a list of numbers, such as the one that json_add_numbers() adds.
 *
 * After a refusal the numbers of the program are as before, also when only the last element is
 * wrong.
 *
 * @param const struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member.
 * @param double *values_out
 *   Receives the numbers, count of them, and only with JSON_OK. With a count of 0, it may be NULL.
 * @param size_t count
 *   How many elements the list has to have. With 0, only an empty list is taken.
 * @param struct json_error *error
 *   Receives the reason. One about an element names its place, from 1: element 3 of the member
 *   "weights" isn't a number.
 *
 * @return enum json_status
 *   JSON_OK for a list with count finite numbers. Otherwise as the top of this file says, where:
 *   - JSON_WRONG_TYPE is for a member that is no array, and for an element that is no number.
 *   - JSON_TOO_SMALL and JSON_TOO_LARGE are for a list with fewer and with more elements.
 *   - JSON_NOT_FINITE is for an element that is NaN or infinite: only a tree that a program built
 *     can have one.
 */
enum json_status json_read_numbers(const struct json *object, const char *name, double *values_out, size_t count, struct json_error *error);

/**
 * Read a member that is a list of counts or sizes, such as the one that json_add_sizes() adds.
 *
 * After a refusal the numbers of the program are as before, as with json_read_numbers().
 *
 * @param const struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member.
 * @param size_t *values_out
 *   Receives the numbers, count of them, and only with JSON_OK. With a count of 0, it may be NULL.
 * @param size_t count
 *   How many elements the list has to have. With 0, only an empty list is taken.
 * @param struct json_error *error
 *   Receives the reason, as from json_read_numbers().
 *
 * @return enum json_status
 *   JSON_OK for a list with count whole numbers from 0 to JSON_LARGEST_WHOLE, and to SIZE_MAX
 *   where that is less. Otherwise as json_read_numbers() says, and JSON_NOT_WHOLE is for an
 *   element with decimals. JSON_TOO_SMALL is also for an element below 0, and JSON_TOO_LARGE for
 *   one above the largest value: the reason tells it from a wrong number of elements.
 */
enum json_status json_read_sizes(const struct json *object, const char *name, size_t *values_out, size_t count, struct json_error *error);

/**
 * Add a member that is a number.
 *
 * Like every call below, it gives nothing: an object that could not take a member remembers the
 * first reason, and json_encode() and json_save() give it. With an object that is NULL or another
 * node, nothing happens. A name that is NULL is remembered as JSON_BAD_ARGUMENT, and missing memory
 * as JSON_NO_MEMORY.
 *
 * @param struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member, which the object copies.
 * @param double value
 *   The number. One that is NaN or infinite is added, and json_encode() refuses the tree with
 *   JSON_NOT_FINITE and this name.
 */
void json_add_double(struct json *object, const char *name, double value);

/**
 * Add a member that is a whole number.
 *
 * @param struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member, which the object copies.
 * @param int value
 *   The number.
 */
void json_add_int(struct json *object, const char *name, int value);

/**
 * Add a member that is a count or a size.
 *
 * @param struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member, which the object copies.
 * @param size_t value
 *   The number. One above JSON_LARGEST_WHOLE is not added, and the object remembers
 *   JSON_TOO_LARGE, because the file would hold its neighbor.
 */
void json_add_size(struct json *object, const char *name, size_t value);

/**
 * Add a member that is a text.
 *
 * @param struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member, which the object copies.
 * @param const char *text
 *   The text, which the object copies. NULL is remembered as JSON_BAD_ARGUMENT.
 */
void json_add_text(struct json *object, const char *name, const char *text);

/**
 * Add a member that is true or false.
 *
 * @param struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member, which the object copies.
 * @param bool value
 *   The value.
 */
void json_add_bool(struct json *object, const char *name, bool value);

/**
 * Add a member that is an array of numbers in one block, as json_numbers() makes it.
 *
 * @param struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member, which the object copies.
 * @param const double *numbers
 *   The numbers, which the object copies. With a count of 0, it may be NULL.
 * @param size_t count
 *   How many there are.
 */
void json_add_numbers(struct json *object, const char *name, const double *numbers, size_t count);

/**
 * Add a member that is an array of counts or sizes in one block, such as the sizes of some layers.
 *
 * It is the same kind of member as the one of json_add_numbers(), so json_read_sizes() and
 * json_read_numbers() both read it.
 *
 * @param struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member, which the object copies.
 * @param const size_t *sizes
 *   The counts or sizes, which the object copies. With a count of 0, it may be NULL. With another
 *   count, NULL is remembered as JSON_BAD_ARGUMENT. When one of them is above JSON_LARGEST_WHOLE,
 *   the list isn't added, and the object remembers JSON_TOO_LARGE.
 * @param size_t count
 *   How many there are. With 0, the array is empty.
 */
void json_add_sizes(struct json *object, const char *name, const size_t *sizes, size_t count);

/**
 * Add a member that is an empty array, and give the array to fill it.
 *
 * @param struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member, which the object copies.
 *
 * @return struct json*
 *   The array, which is the object's: nobody frees it. NULL when it could not be added. Each call
 *   that adds takes that NULL, so nobody has to ask here.
 */
struct json* json_add_array(struct json *object, const char *name);

/**
 * Add a member that is an empty object, and give the object to fill it.
 *
 * @param struct json *object
 *   The object.
 * @param const char *name
 *   The name of the member, which the object copies.
 *
 * @return struct json*
 *   The new object, which is the first one's: nobody frees it. NULL when it could not be added.
 *   Each call that adds takes that NULL, so nobody has to ask here.
 */
struct json* json_add_object(struct json *object, const char *name);

#endif // JSON_MEMBERS_H
