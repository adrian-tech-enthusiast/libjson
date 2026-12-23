#ifndef ESCAPE_H
#define ESCAPE_H

#include <strutils.h>

/**
 * Reads the JSON string at the position of the tokenizer.
 *
 * The result holds the real characters: each escape becomes its character, and
 * \uXXXX becomes UTF-8. On success the position stays on the closing quote. On
 * failure it doesn't move.
 *
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer, with its position on the opening quote.
 *
 * @return char*
 *   The characters, which the caller frees. NULL when no string starts at the
 *   position, it never closes, it has a wrong escape or a control character that
 *   isn't escaped, or the memory is missing.
 */
char *json_read_string(struct string_tokenizer *tokenizer);

/**
 * Appends a text to the tokenizer as a JSON string, between two quotes.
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
