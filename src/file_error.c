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
 * @brief Write down why libfile could not read or write a file.
 */

#include <stddef.h>
#include <file.h>
#include "error.h"
#include "file_error.h"

/** {@inheritdoc} */
void json_internal_set_file_error(struct json_error *error, enum file_status file_status, enum json_status file_refusal, int system_error) {
  if (file_status == FILE_NO_MEMORY) {
    json_internal_set_error(error, JSON_NO_MEMORY, "the memory is missing");
    return;
  }

  // The reason of the system is in the language of the program. One that is too long loses its end.
  char reason[JSON_REASON_SIZE];
  file_error_text(file_status, system_error, NULL, reason, sizeof(reason));
  json_internal_set_error(error, (file_status == FILE_NAME_NOT_SYNCED) ? JSON_NAME_NOT_SYNCED : file_refusal, reason);
  if (error != NULL) {
    error->system_error = system_error;
  }
}
