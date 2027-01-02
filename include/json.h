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
 * @brief Read, build and write JSON.
 *
 * This header includes one for each subject. A program that needs one subject can include that
 * header alone:
 *
 * 1. json_status_codes.h has all answers, and the error with its place and its reason.
 * 2. json_tree.h has the nodes of a tree: make them, put them together, walk through them.
 * 3. json_text.h reads a text into a tree, and writes a tree as a text.
 * 4. json_file.h does the same with a file.
 * 5. json_find.h finds a value by its path or its place.
 *
 * The library keeps nothing between two calls, so several threads can use it at the same time, each
 * with a tree of its own.
 */

#ifndef JSON_H
#define JSON_H

#include "json_file.h"
#include "json_find.h"
#include "json_members.h"
#include "json_status_codes.h"
#include "json_text.h"
#include "json_tree.h"

#endif // JSON_H
