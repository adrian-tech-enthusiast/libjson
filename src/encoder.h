/**
 * @file encoder.h
 * @brief Write the nodes of a tree as JSON.
 */

#ifndef ENCODER_H
#define ENCODER_H

#include <strutils.h>
#include "../include/json.h"

/**
 * Append the text of a node, with everything in it, to the text of a tokenizer.
 *
 * @param struct json *json_object
 *   The node to encode.
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 * @param size_t level
 *   The number of arrays and objects around the value: 0 for the text's own one.
 *
 * @return int
 *   0 on success; otherwise 1, with the reason in errno: EINVAL when the value
 *   can't be written as JSON or lies deeper than JSON_MAX_DEPTH allows, ENOMEM
 *   when the memory is missing.
 */
int json_encode_value(struct json *json_object, struct string_tokenizer *tokenizer, size_t level);

#endif // ENCODER_H
