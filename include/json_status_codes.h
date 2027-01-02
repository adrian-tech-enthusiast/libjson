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
 * @file json_status_codes.h
 * @brief All answers of libjson: how a call ended, the error with its place and its reason, and a
 *   sentence for each status.
 */

#ifndef JSON_STATUS_CODES_H
#define JSON_STATUS_CODES_H

#include <stddef.h>

/**
 * The size of the reason in struct json_error, with its closing zero byte.
 */
#define JSON_REASON_SIZE 160

/**
 * The room for the sentence of an error, with its place: what json_error_text() writes.
 */
#define JSON_ERROR_TEXT_SIZE 256

/**
 * How a call ended.
 */
enum json_status {

  /**
   * It worked.
   */
  JSON_OK = 0,

  /**
   * The call is wrong: a pointer that it needs is NULL, a limit is 0, the least value of a call is
   * above its largest, or a list has more names than an array can have.
   */
  JSON_BAD_ARGUMENT = 1,

  /**
   * There is not enough memory.
   */
  JSON_NO_MEMORY = 2,

  /**
   * A number of a tree is NaN or infinite. JSON has neither, so the tree can't be written.
   */
  JSON_NOT_FINITE = 3,

  /**
   * Something is above a limit: a file has more bytes than the call allows, arrays and objects lie
   * deeper inside each other than JSON_MAX_DEPTH levels, a number of a text is above the largest
   * double, or a number or a text is above the largest value or the greatest length of the call.
   */
  JSON_TOO_LARGE = 4,

  /**
   * A text isn't JSON. The error has the line, the column and the reason.
   */
  JSON_WRONG_FORM = 5,

  /**
   * The system couldn't read the file. The error has the system's number.
   */
  JSON_READ_FAILED = 6,

  /**
   * The system couldn't write the file, and an earlier one is as it was. The error has the
   * system's number.
   */
  JSON_WRITE_FAILED = 7,

  /**
   * A value has another type than the call needs: a text where a number is read, or an array
   * where an object is.
   */
  JSON_WRONG_TYPE = 8,

  /**
   * A number has decimals where a whole number is read.
   */
  JSON_NOT_WHOLE = 9,

  /**
   * A number is below the least value of the call, or a text is shorter than its least length.
   */
  JSON_TOO_SMALL = 10,

  /**
   * An object has no member with the name.
   */
  JSON_MEMBER_MISSING = 11,

  /**
   * An object has a member whose name the program doesn't know.
   */
  JSON_MEMBER_UNKNOWN = 12,

  /**
   * An object has two members with one name.
   */
  JSON_MEMBER_TWICE = 13,

  /**
   * The new file is complete and has its name, and waiting until the name is on the disk has
   * failed. After a power cut, the earlier file can be there again. The error has the system's
   * number.
   */
  JSON_NAME_NOT_SYNCED = 14,
};

/**
 * Why something was refused, and where. A call that takes one fills it in every case: after a good
 * answer the status is JSON_OK, the numbers are 0 and the reason is the empty text.
 */
struct json_error {

  /**
   * The kind of the refusal. It is the status that the call gave. For a call that gives a pointer,
   * it says why the pointer is NULL.
   *
   * @var enum json_status status.
   */
  enum json_status status;

  /**
   * The line of the text, from 1. 0 when the reason has no place: it is about a tree, a call or a
   * member, there is not enough memory, or the file can't be read.
   *
   * @var size_t line.
   */
  size_t line;

  /**
   * The byte in that line, from 1. 0 when the line is 0. A letter with an accent has two bytes or
   * more in UTF-8.
   *
   * @var size_t column.
   */
  size_t column;

  /**
   * The number that the system gave for a read or a write that failed, or for a name that isn't on
   * the disk, as errno has it. 0 when the system refused nothing.
   *
   * @var int system_error.
   */
  int system_error;

  /**
   * The reason without its place, such as "a comma or ] is expected here". One about a member
   * names it: the member "port" isn't a whole number. A name is shown with its first 79 bytes, and
   * with a space for each control character.
   *
   * @var char reason[JSON_REASON_SIZE].
   */
  char reason[JSON_REASON_SIZE];
};

/**
 * Give the sentence for a status, for a message.
 *
 * It says the kind of a refusal. The reason of an error says more: which rule, which member.
 *
 * @param enum json_status status
 *   The status.
 *
 * @return const char*
 *   The sentence, in English, with a point at its end. It is a constant, so nobody frees it. A
 *   number that is no status gives a sentence that says so.
 */
const char* json_status_text(enum json_status status);

/**
 * Write the sentence of an error, with its place in front, for a message.
 *
 * It is for example "line 3, column 14: a comma or ] is expected here", or the reason alone when
 * it has no place. An error without a refusal gives the empty text.
 *
 * @param const struct json_error *error
 *   The error. NULL gives the empty text.
 * @param char text_out[static JSON_ERROR_TEXT_SIZE]
 *   Receives the sentence, which always fits and ends with a zero byte.
 */
void json_error_text(const struct json_error *error, char text_out[static JSON_ERROR_TEXT_SIZE]);

/**
 * Refuse something that this library can't judge, in the same error.
 *
 * A library that reads its own objects knows more about them: that the rows of a table have to be
 * equally long, for example. With this function its refusal looks like the others, so the program
 * prints each of them with json_error_text():
 *
 *   if (row_length != column_count) {
 *     json_refuse(error, JSON_WRONG_FORM, "the rows differ in length");
 *     return NULL;
 *   }
 *
 * A reason that is too long for the error is cut between two characters. A control character, such
 * as a line break, becomes a space.
 *
 * @param struct json_error *error
 *   Receives the status and the reason, without a line, a column and a number of the system. NULL
 *   when the caller doesn't want it: then nothing happens.
 * @param enum json_status status
 *   The kind of the refusal: the one that fits best, and not JSON_OK.
 * @param const char *reason
 *   The reason, without a point at its end. It may stand in the error itself. NULL gives the empty
 *   text.
 */
void json_refuse(struct json_error *error, enum json_status status, const char *reason);

#endif // JSON_STATUS_CODES_H
