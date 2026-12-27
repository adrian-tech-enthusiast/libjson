/**
 * @file decode_value.h
 * @brief Read the values of a JSON text, and make a tree of them.
 */

#ifndef DECODE_VALUE_H
#define DECODE_VALUE_H

#include "decoder.h"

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

#endif // DECODE_VALUE_H
