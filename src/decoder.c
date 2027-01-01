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
 * @file decoder.c
 * @brief Refuse a JSON text that is being read, and tell its end from a zero byte inside of it.
 */

#include "decoder.h"

/** {@inheritdoc} */
enum json_status json_internal_refuse(struct json_decoder *decoder, const char *stop, const char *reason) {
  decoder->reason = reason;

  // Whoever reads the text stops at a zero byte, as at the end. Only here somebody asks which
  // of the two it was.
  if (*stop == '\0' && stop != decoder->end) {
    decoder->position = stop;
    decoder->reason = "JSON has no zero byte";
  }
  return JSON_WRONG_FORM;
}

/** {@inheritdoc} */
enum json_status json_internal_refuse_size(struct json_decoder *decoder, const char *reason) {
  decoder->reason = reason;
  return JSON_TOO_LARGE;
}
