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
 * @brief Write down why a text, a tree or a file was refused, or that it wasn't.
 */

#ifndef ERROR_H
#define ERROR_H

#include <stddef.h>
#include "../include/json_status_codes.h"

/**
 * Write down that all went well, so that nothing of an earlier refusal stays.
 *
 * @param struct json_error *error
 *   Receives JSON_OK; NULL when the caller doesn't want it.
 */
void json_internal_clear_error(struct json_error *error);

/**
 * Write down a reason that has no place.
 *
 * @param struct json_error *error
 *   Receives the reason; NULL when the caller doesn't want it.
 * @param enum json_status status
 *   The kind of the refusal.
 * @param const char *reason
 *   The reason.
 */
void json_internal_set_error(struct json_error *error, enum json_status status, const char *reason);

/**
 * Write down a reason, and find the line and the column of its place in a text.
 *
 * @param struct json_error *error
 *   Receives the reason and its place; NULL when the caller doesn't want it.
 * @param enum json_status status
 *   The kind of the refusal.
 * @param const char *reason
 *   The reason, without its place.
 * @param const char *text
 *   The text.
 * @param size_t position
 *   The byte of the text that the reason belongs to, from 0.
 */
void json_internal_set_error_in_text(struct json_error *error, enum json_status status, const char *reason, const char *text, size_t position);

#endif // ERROR_H
