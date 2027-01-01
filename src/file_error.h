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
 * @brief Say with a status of libjson why libfile could not read or write a file.
 */

#ifndef FILE_ERROR_H
#define FILE_ERROR_H

#include <file_status_codes.h>
#include "../include/json_status_codes.h"

/**
 * Translate a status of libfile.
 *
 * @param enum file_status status
 *   What libfile gave.
 * @param enum json_status other_status
 *   The status for what the system refuses: JSON_READ_FAILED or JSON_WRITE_FAILED.
 *
 * @return enum json_status
 *   JSON_OK, JSON_BAD_ARGUMENT or JSON_NO_MEMORY for the same answer of libfile, and the other
 *   status for each answer that is about the file.
 */
enum json_status json_internal_translate_file_status(enum file_status status, enum json_status other_status);

#endif // FILE_ERROR_H
