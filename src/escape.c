/**
 * @file escape.c
 * @brief The short escapes of a JSON string, such as \n, for the files that read and write one.
 */

#include <limits.h>
#include <stddef.h>
#include "escape.h"

/**
 * What the files that read and write a string assume about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(CHAR_BIT == 8, "libjson needs bytes of 8 bits: it writes its texts in UTF-8, and a control character with two digits");

/**
 * The letters that follow the backslash in a short escape, and the characters
 * that they stand for, in the same order (RFC 8259, section 7).
 */
static const char escape_letters[] = "\"\\bfnrt/";
static const char escaped_characters[] = "\"\\\b\f\n\r\t/";

/**
 * Translate one side of a short escape into the other.
 *
 * @param char character
 *   The character to translate.
 * @param const char *from
 *   The list that has the character.
 * @param const char *to
 *   The list with the translations, in the same order.
 *
 * @return char
 *   The translation, or the NUL character when the list doesn't have the character.
 */
static char translate_escape(char character, const char *from, const char *to) {
  for (size_t i = 0; from[i] != '\0'; i++) {
    if (from[i] == character) {
      return to[i];
    }
  }
  return '\0';
}

/** {@inheritdoc} */
char json_internal_find_escaped_character(char letter) {
  return translate_escape(letter, escape_letters, escaped_characters);
}

/** {@inheritdoc} */
char json_internal_find_escape_letter(char character) {
  return translate_escape(character, escaped_characters, escape_letters);
}
