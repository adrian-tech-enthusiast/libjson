/**
 * @file escape.h
 * @brief Read and write the strings of a JSON text, with their escapes.
 */

#ifndef ESCAPE_H
#define ESCAPE_H

#include <strutils.h>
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
char* json_internal_read_string(struct json_decoder *decoder);

/**
 * Append a text as a JSON string, between two quotes.
 *
 * A quote, a backslash and each control character are written as an escape. All
 * other characters stay as they are.
 *
 * @param struct st_buffer *buffer
 *   The buffer. It remembers when the memory is missing.
 * @param const char *text
 *   The characters of the string.
 */
void json_internal_write_string(struct st_buffer *buffer, const char *text);

#endif // ESCAPE_H
