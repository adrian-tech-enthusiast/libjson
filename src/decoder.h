#ifndef DECODER_H
#define DECODER_H

#include <strutils.h>
#include "../include/json.h"

/**
 * Decodes a whole JSON text: one value, with white space around it or none.
 *
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance, at the start of the text.
 *
 * @return struct json*
 *   Returns the decoded JSON object instance; otherwise, NULL.
 */
struct json *json_decode_text(struct string_tokenizer *tokenizer);

#endif // DECODER_H
