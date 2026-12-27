/**
 * @file escape.h
 * @brief Read and write the strings of a JSON text, with their escapes.
 */

#ifndef ESCAPE_H
#define ESCAPE_H

#include <strutils.h>

/**
 * Read the JSON string at the position of the tokenizer.
 *
 * The result holds the real characters: each escape becomes its character, and
 * \uXXXX becomes UTF-8. On success the position stays on the closing quote. When
 * the string is refused, the position goes to where the reason is.
 *
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer, with its position on the opening quote.
 * @param const char **reason_out
 *   Receives why the string is refused, or NULL when it isn't.
 *
 * @return char*
 *   The characters, which the caller frees with allocator_free(). NULL when the
 *   string never closes, or it has a wrong escape or a control character that
 *   isn't escaped, and NULL without a reason when the memory is missing.
 */
char *json_read_string(struct string_tokenizer *tokenizer, const char **reason_out);

/**
 * Append a text to the tokenizer as a JSON string, between two quotes.
 *
 * A quote, a backslash and each control character are written as an escape. All
 * other characters stay as they are.
 *
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 * @param const char *string
 *   The characters of the string.
 *
 * @return int
 *   0 when the string was appended, or 1 when the memory is missing.
 */
int json_write_string(struct string_tokenizer *tokenizer, const char *string);

#endif // ESCAPE_H
