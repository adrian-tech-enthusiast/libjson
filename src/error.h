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
 * @file error.h
 * @brief Write down why a text or a file was refused.
 */

#ifndef ERROR_H
#define ERROR_H

#include <stddef.h>
#include "../include/json.h"

/**
 * Write down a reason with its place.
 *
 * @param struct json_error *error
 *   Receives the reason; NULL when the caller doesn't want it.
 * @param const char *reason
 *   The reason, without its place.
 * @param size_t line
 *   The line, from 1, or 0 when the reason has no place.
 * @param size_t column
 *   The byte in that line, from 1, or 0 when the reason has no place.
 */
void json_internal_set_error(struct json_error *error, const char *reason, size_t line, size_t column);

/**
 * Write down a reason, and find the line and the column of its place in a text.
 *
 * @param struct json_error *error
 *   Receives the reason and its place; NULL when the caller doesn't want it.
 * @param const char *reason
 *   The reason, without its place.
 * @param const char *text
 *   The text.
 * @param size_t position
 *   The byte of the text that the reason belongs to, from 0.
 */
void json_internal_set_error_in_text(struct json_error *error, const char *reason, const char *text, size_t position);

#endif // ERROR_H
