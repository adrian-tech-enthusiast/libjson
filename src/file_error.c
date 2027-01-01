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
 * @file file_error.c
 * @brief Say with a status of libjson why libfile could not read or write a file.
 */

#include "file_error.h"

/** {@inheritdoc} */
enum json_status json_internal_translate_file_status(enum file_status status, enum json_status other_status) {
  if (status == FILE_OK) {
    return JSON_OK;
  }
  if (status == FILE_BAD_ARGUMENT) {
    return JSON_BAD_ARGUMENT;
  }
  return (status == FILE_NO_MEMORY) ? JSON_NO_MEMORY : other_status;
}
