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
 * @file json_file.h
 * @brief Read a file into a tree, and write a tree to a file that appears whole or not at all.
 */

#ifndef JSON_FILE_H
#define JSON_FILE_H

#include <stddef.h>
#include "json_status_codes.h"
#include "json_tree.h"

/**
 * Read a file into a tree.
 *
 * A file with a zero byte is refused, wherever the byte is: JSON has none, and a C text would end
 * there.
 *
 * A pipe is read to its end or to the limit, so the call waits for the program that writes into
 * it. With JSON_NO_LIMIT, a path such as /dev/zero, which has no end, takes all the memory.
 *
 * @param const char *path
 *   The path of the file.
 * @param size_t max_length
 *   The largest number of bytes that the file may have. JSON_NO_LIMIT takes every file, and 0 is
 *   refused.
 * @param struct json_error *error
 *   Receives the kind, the place and the reason of a refusal. A file that can't be read has the
 *   system's number, and its reason in the language that the program has set. A zero byte is a
 *   mistake with its place, like any other: the first mistake of the text is the reason. It may be
 *   NULL.
 *
 * @return struct json*
 *   The tree, which the caller frees with json_destroy(). NULL when it is refused, and the status
 *   of the error is then JSON_READ_FAILED when the system refuses, such as ENOENT for a file that
 *   isn't there, JSON_TOO_LARGE for a file above the limit, what json_decode() gives for its text,
 *   JSON_NO_MEMORY, or JSON_BAD_ARGUMENT for a path that is NULL and for a limit of 0.
 */
struct json* json_open(const char *path, size_t max_length, struct json_error *error);

/**
 * Write a tree to a file, and keep an earlier file when something fails.
 *
 * The text goes to "<path>.unfinished" first, and gets its name when it is complete. So the
 * program needs the right to create a file in this folder. The new file has the permissions of the
 * earlier one. A symbolic link at the path is replaced by the new file, and the file that it leads
 * to stays as it was.
 *
 * It waits until the text is on the disk, and then the name, which stands in its folder. So a
 * power cut leaves the earlier file or the new one, and after JSON_OK the new one. The folder has
 * to be one that the program may read. That takes a few milliseconds for each file. Who writes
 * thousands of small files gives the text of json_encode() to file_put_contents() of libfile, with
 * FILE_NOT_SYNCED.
 *
 * The unfinished file is deleted but in one case: when all is written and only the name can't be
 * given, it stays, so that nothing is lost. file_delete_draft() of libfile deletes it then.
 *
 * @param const struct json *node
 *   The root of the tree, or any node in it, as json_encode() takes it.
 * @param const char *path
 *   The path of the file.
 * @param struct json_error *error
 *   Receives the kind and the reason of a refusal, and the system's number for a write that
 *   failed. It may be NULL.
 *
 * @return enum json_status
 *   JSON_OK when the whole text is in the file, and on the disk. JSON_NAME_NOT_SYNCED when it is in
 *   the file, and only the folder can't be written to the disk, with the system's number. After
 *   every other answer an earlier file is as it was:
 *
 *   - What json_encode() gives for a tree that can't be written, such as JSON_NOT_FINITE.
 *   - JSON_WRITE_FAILED when the system refuses, with its number: ENOENT for a folder that isn't
 *     there, ENOSPC for a full disk, EWOULDBLOCK while another program or thread is saving to
 *     this path, and EINVAL for a path that leads to a pipe or a device.
 *   - JSON_NO_MEMORY, and JSON_BAD_ARGUMENT for a pointer that is NULL.
 */
enum json_status json_save(const struct json *node, const char *path, struct json_error *error);

#endif // JSON_FILE_H
