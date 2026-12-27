/**
 * @file encode_string.h
 * @brief Write a string of a JSON text.
 */

#ifndef ENCODE_STRING_H
#define ENCODE_STRING_H

#include <strutils.h>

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
void json_internal_encode_string(struct st_buffer *buffer, const char *text);

#endif // ENCODE_STRING_H
