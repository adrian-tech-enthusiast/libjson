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
 * @file status_codes.c
 * @brief The sentence of each status.
 */

#include "../include/json_status_codes.h"

/** {@inheritdoc} */
const char* json_status_text(enum json_status status) {
  switch (status) {
    case JSON_OK:
      return "It worked.";
    case JSON_BAD_ARGUMENT:
      return "The call is wrong: something that it needs is NULL, or a limit or a count makes no sense.";
    case JSON_NO_MEMORY:
      return "There is not enough memory.";
    case JSON_NOT_FINITE:
      return "A number is NaN or infinite, and JSON has neither.";
    case JSON_TOO_LARGE:
      return "Something is above a limit.";
    case JSON_WRONG_FORM:
      return "The text isn't JSON.";
    case JSON_READ_FAILED:
      return "The system couldn't read the file.";
    case JSON_WRITE_FAILED:
      return "The system couldn't write the file.";
    case JSON_WRONG_TYPE:
      return "The value has another type.";
    case JSON_NOT_WHOLE:
      return "The number has decimals, and a whole one is needed.";
    case JSON_TOO_SMALL:
      return "Something is below a limit.";
    case JSON_MEMBER_MISSING:
      return "The object has no member with this name.";
    case JSON_MEMBER_UNKNOWN:
      return "The object has a member with an unknown name.";
    case JSON_MEMBER_TWICE:
      return "The object has two members with one name.";
    case JSON_NAME_NOT_SYNCED:
      return "The file is written, and its name may not be on the disk.";
    default:
      return "This number is no status of libjson.";
  }
}
