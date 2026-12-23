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
 * @param size_t level
 *   The number of arrays and objects around the value: 0 for the text's own one.
 *
 * @return int
 *   Returns 1 when the encoding succeeded; otherwise, 0, also when the value lies
 *   deeper than JSON_MAX_DEPTH allows.
 */
int json_encode_value(struct json *json_object, struct string_tokenizer *tokenizer, size_t level);

#endif // ENCODER_H
