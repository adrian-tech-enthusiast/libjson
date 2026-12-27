/**
 * @file decoder.h
 * @brief Make the tree of a JSON text.
 */

#ifndef DECODER_H
#define DECODER_H

#include <strutils.h>
#include "../include/json.h"

/**
 * The reason when a text goes on with something that is no value, or ends.
 */
#define JSON_MISSING_VALUE "a value is expected here"

/**
 * A JSON text that is being decoded.
 */
struct json_decoder {

  /**
   * The text with the position in it. After a refusal, the position is where the
   * reason is.
   *
   * @var struct string_tokenizer *tokenizer.
   */
  struct string_tokenizer *tokenizer;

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
struct json *json_decode_text(struct json_decoder *decoder);

#endif // DECODER_H
