/**
 * @file decoder.h
 * @brief A JSON text that is being read, and what makes a tree of it.
 */

#ifndef DECODER_H
#define DECODER_H

#include "../include/json.h"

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
   * Why the text was refused, or NULL when it wasn't. A decoding that fails
   * without a reason here had no memory.
   *
   * @var const char *reason.
   */
  const char *reason;
};

/**
 * Decode a whole JSON text: one value, with white space around it or none.
 *
 * @param struct json_decoder *decoder
 *   The decoder, at the start of the text and without a reason.
 *
 * @return struct json*
 *   The tree. NULL when the text is refused, with the reason in the decoder, or
 *   when the memory is missing.
 */
struct json* json_internal_decode_text(struct json_decoder *decoder);

#endif // DECODER_H
