#ifndef JSON_COPY_H
#define JSON_COPY_H

/**
 * Copies a string into a new heap block.
 *
 * The copy holds the text and its terminator in a block of its own; the
 * caller owns the block and frees it with free().
 *
 * @param const char* string
 *   The string to copy.
 *
 * @return char*
 *   Returns the copied string; otherwise, NULL.
 */
char *json_copy_string(const char *string);

#endif /* JSON_COPY_H */
