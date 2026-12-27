/**
 * @file escape.h
 * @brief The short escapes of a JSON string (RFC 8259, section 7).
 */

#ifndef ESCAPE_H
#define ESCAPE_H

/**
 * Find the character that a short escape stands for.
 *
 * @param char letter
 *   What follows the backslash, such as 'n'.
 *
 * @return char
 *   The character, such as a line feed. The NUL character when JSON has no such escape.
 */
char json_internal_find_escaped_character(char letter);

/**
 * Find the short escape of a character.
 *
 * @param char character
 *   The character, such as a line feed.
 *
 * @return char
 *   What follows the backslash, such as 'n'. The NUL character when there is no short escape.
 */
char json_internal_find_escape_letter(char character);

#endif // ESCAPE_H
