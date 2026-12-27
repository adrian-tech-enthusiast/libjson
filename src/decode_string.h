/**
 * @file decode_string.h
 * @brief Read a string of a JSON text.
 */

#ifndef DECODE_STRING_H
#define DECODE_STRING_H

#include "decoder.h"

/**
 * Read the string at the position of the decoder, and move behind it.
 *
 * The result holds the real characters: each escape becomes its character, and
 * \uXXXX becomes UTF-8.
 *
 * @param struct json_decoder *decoder
 *   The decoder, on the opening quote. When the string is refused, it gets the reason and
 *   its place.
 *
 * @return char*
 *   The characters, which the caller frees with allocator_free(). NULL when the
 *   string never closes, or it has a wrong escape or a control character that
 *   isn't escaped, and NULL without a reason when the memory is missing.
 */
char* json_internal_decode_string(struct json_decoder *decoder);

#endif // DECODE_STRING_H
