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
 * @file file_error.h
 * @brief Write down why libfile could not read or write a file.
 */

#ifndef FILE_ERROR_H
#define FILE_ERROR_H

#include <file_status_codes.h>
#include "../include/json_status_codes.h"

/**
 * Write down why libfile refused a file: JSON_NO_MEMORY when there is not enough memory,
 * JSON_NAME_NOT_SYNCED when only the name isn't on the disk, and the status for the file otherwise.
 *
 * @param struct json_error *error
 *   Receives the reason and the system's number; NULL when the caller doesn't want it.
 * @param enum file_status file_status
 *   What libfile gave, which isn't FILE_OK.
 * @param enum json_status file_refusal
 *   The status for what is about the file: JSON_READ_FAILED or JSON_WRITE_FAILED.
 * @param int system_error
 *   The system's number.
 */
void json_internal_set_file_error(struct json_error *error, enum file_status file_status, enum json_status file_refusal, int system_error);

#endif // FILE_ERROR_H
