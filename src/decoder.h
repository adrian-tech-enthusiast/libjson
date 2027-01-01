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
 * @file decoder.h
 * @brief A JSON text that is being read: the place in it, its end, and why it is refused.
 */

#ifndef DECODER_H
#define DECODER_H

#include "../include/json_status_codes.h"

/**
 * A JSON text that is being decoded.
 */
struct json_decoder {

  /**
   * The next character of the text. After a refusal, the place that the reason belongs to.
   *
   * @var const char *position.
   */
  const char *position;

  /**
   * The closing zero byte of the text. One that stands before it is a mistake.
   *
   * @var const char *end.
   */
  const char *end;

  /**
   * Why the text was refused, or NULL when it wasn't. Missing memory has no reason here, because
   * it has no place.
   *
   * @var const char *reason.
   */
  const char *reason;
};

/**
 * Refuse a text that isn't JSON: write down why, and where.
 *
 * When a zero byte inside of the text ended the reading, that byte is the reason and the place.
 *
 * @param struct json_decoder *decoder
 *   The decoder, at the place that the reason belongs to.
 * @param const char *stop
 *   The character that ended the reading: the one at the position, or a later one when the
 *   reason belongs to the start of a string, a number or a word.
 * @param const char *reason
 *   Why the text is refused, unless it is for a zero byte.
 *
 * @return enum json_status
 *   JSON_WRONG_FORM, for the caller to return.
 */
enum json_status json_internal_refuse(struct json_decoder *decoder, const char *stop, const char *reason);

/**
 * Refuse a text for something at the position that is above a limit.
 *
 * @param struct json_decoder *decoder
 *   The decoder, at the place that the reason belongs to.
 * @param const char *reason
 *   Why the text is refused.
 *
 * @return enum json_status
 *   JSON_TOO_LARGE, for the caller to return.
 */
enum json_status json_internal_refuse_size(struct json_decoder *decoder, const char *reason);

#endif // DECODER_H
