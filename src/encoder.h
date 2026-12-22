#ifndef ENCODER_H
#define ENCODER_H

#include <strutils.h>
#include "../include/json.h"

/**
 * Encodes the given JSON object, and appends its text to the string of the tokenizer.
 *
 * @param struct json *json_object
 *   The JSON object to encode.
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 *
 * @return int
 *   Returns 1 when the encoding succeeded; otherwise, 0.
 */
int json_encode_value(struct json *json_object, struct string_tokenizer *tokenizer);

#endif // ENCODER_H
