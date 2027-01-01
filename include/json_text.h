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
 * @file json_text.h
 * @brief Read a JSON text into a tree, and write a tree as a JSON text.
 *
 * @see https://www.rfc-editor.org/rfc/rfc8259
 *   RFC 8259, "The JavaScript Object Notation (JSON) Data Interchange Format", 2017.
 * @see https://ecma-international.org/publications-and-standards/standards/ecma-404/
 *   ECMA-404, "The JSON data interchange syntax", 3rd edition, 2026. The same grammar.
 * @see https://www.rfc-editor.org/rfc/rfc3629
 *   RFC 3629, "UTF-8, a transformation format of ISO 10646", 2003.
 */

#ifndef JSON_TEXT_H
#define JSON_TEXT_H

#include "json_status_codes.h"
#include "json_tree.h"

/**
 * How deep arrays and objects may lie inside each other in a JSON text. Each [ and each { on the
 * way to a value is one level, also an empty one: [[]] has two. RFC 8259 allows such a limit
 * (section 9).
 *
 * json_decode() and json_encode() need some of the stack for each level. All 512 together take
 * about 40 KiB, and about 160 KiB when the library is built without optimization. The usual stack
 * has far more, and a thread with a small one needs at least that much.
 */
#define JSON_MAX_DEPTH 512

/**
 * Read a JSON text into a tree.
 *
 * The text is one value, with white space around it or none: a space, a tab, a line feed and a
 * carriage return (RFC 8259, section 2). The same four characters may stand between two parts of
 * the text, and no other. A text without a value is refused, and so is one that has more behind
 * its value, or is nested deeper than JSON_MAX_DEPTH levels. A byte order mark before the text,
 * which some editors write, is refused too (section 8.1).
 *
 * The strings and the names of the tree hold their real characters (RFC 8259, section 7): \n
 * becomes a line break, and \uXXXX becomes UTF-8 (RFC 3629, section 3). A string that never
 * closes, an escape that JSON doesn't have, half of a surrogate pair and a control character that
 * isn't escaped are refused. So is \u0000, because a C text can't hold it.
 *
 * Nobody looks whether the bytes above 127 are UTF-8, as RFC 8259 asks for between systems
 * (section 8.1). They stay as they are.
 *
 * The decimal sign of a number is a point, whatever language the program has set. A number that
 * is too large for a double is refused. One that is too small becomes the nearest double, or 0.
 *
 * A number is kept as a double. Whole numbers up to 2^53 (9007199254740992) on both sides of 0
 * are exact, and a longer one can become its neighbor. So an id of that length belongs in a string
 * (RFC 8259, section 6).
 *
 * A name that stands twice in one object is no mistake in the grammar. Names should be unique, and
 * programs differ in what they do with a second one (RFC 8259, section 4). Here both members stay
 * in the tree, in the order of the text. json_find() gives the first one, and json_check_members()
 * refuses the second.
 *
 * @param const char *text
 *   The text.
 * @param struct json_error *error
 *   Receives the kind, the place and the reason of a refusal. It may be NULL.
 *
 * @return struct json*
 *   The tree, which the caller frees with json_destroy(). NULL when it is refused, and the status
 *   of the error is then JSON_WRONG_FORM for a text that isn't JSON, JSON_TOO_LARGE for one that
 *   is nested too deep or has a number that is too large for a double, JSON_NO_MEMORY, or
 *   JSON_BAD_ARGUMENT for a text that is NULL.
 */
struct json* json_decode(const char *text, struct json_error *error);

/**
 * Write a tree as a JSON text.
 *
 * In a string or a name, a quote, a backslash and each control character are written as an escape.
 * All other characters stay as they are, so a tree in UTF-8 gives JSON in UTF-8.
 *
 * The decimal sign of a number is a point, whatever language the program has set, and json_decode()
 * reads the same number back, bit for bit. It has as few digits as printf() needs for that: 0.1 is
 * written as 0.1, and 0.1 + 0.2 as 0.30000000000000004.
 *
 * @param const struct json *node
 *   The root of the tree, or any node in it: the text has this node with what is in it, and
 *   without its name.
 * @param struct json_error *error
 *   Receives the kind and the reason of a refusal. It may be NULL.
 *
 * @return char*
 *   The text, which the caller frees with allocator_free(). NULL when the tree is refused, and the
 *   status of the error is then:
 *
 *   - JSON_NOT_FINITE for a number that is NaN or infinite. The reason names its member.
 *   - JSON_TOO_LARGE when arrays and objects lie deeper inside each other than JSON_MAX_DEPTH
 *     levels, because json_decode() couldn't read the text again.
 *   - What an array or an object remembers of a child that it could not take: JSON_NO_MEMORY,
 *     JSON_BAD_ARGUMENT, or JSON_TOO_LARGE for a size above JSON_LARGEST_WHOLE.
 *   - JSON_NO_MEMORY when the memory for the text is missing.
 *   - JSON_BAD_ARGUMENT for a node that is NULL.
 */
char* json_encode(const struct json *node, struct json_error *error);

#endif // JSON_TEXT_H
