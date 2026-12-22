#ifndef DECODER_H
#define DECODER_H

#include <strutils.h>
#include "../include/json.h"

/**
 * Decodes the JSON value at the position of the tokenizer.
 *
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 *
 * @return struct json*
 *   Returns the decoded JSON object instance; otherwise, NULL.
 */
struct json *json_decode_value(struct string_tokenizer *tokenizer);

#endif // DECODER_H
