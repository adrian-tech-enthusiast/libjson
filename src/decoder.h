#ifndef JSON_DECODER_H
#define JSON_DECODER_H

#include <strutils.h>
#include "../include/json.h"

/**
 * Decodes the given a JSON encoded string and converts it into a JSON object.
 *
 * @param struct string_tokenizer* tokenizer
 *   The string tokenizer instance.
 *
 * @return struct json*
 *   Returns the decoded JSON object instance; otherwise, NULL.
 */
struct json* _decode_json(struct string_tokenizer* tokenizer);

/**
 * Decodes a JSON string value.
 *
 * @param struct string_tokenizer* tokenizer
 *   The string tokenizer instance.
 *
 * @return struct json*
 *   Returns the decoded JSON object instance; otherwise, NULL.
 */
struct json* _decode_json_string(struct string_tokenizer* tokenizer);

/**
 * Decodes a JSON number value.
 *
 * The number must be valid JSON (RFC 8259, section 6): a run that is not
 * one JSON number, or that overflows a double, fails the decode.
 *
 * @param struct string_tokenizer* tokenizer
 *   The string tokenizer instance.
 *
 * @return struct json*
 *   Returns the decoded JSON object instance; otherwise, NULL.
 */
struct json* _decode_json_number(struct string_tokenizer* tokenizer);

/**
 * Decodes a JSON boolean value.
 *
 * @param struct string_tokenizer* tokenizer
 *   The string tokenizer instance.
 *
 * @return struct json*
 *   Returns the decoded JSON object instance; otherwise, NULL.
 */
struct json* _decode_json_boolean(struct string_tokenizer* tokenizer);

/**
 * Decodes a JSON null value.
 *
 * @param struct string_tokenizer* tokenizer
 *   The string tokenizer instance.
 *
 * @return struct json*
 *   Returns the decoded JSON object instance; otherwise, NULL.
 */
struct json* _decode_json_null(struct string_tokenizer* tokenizer);

/**
 * Decodes a JSON array value.
 *
 * An empty array, [], decodes to the array without elements that
 * json_array() builds. A document that fails to decode frees the elements
 * decoded so far before the NULL return, so no node of the partial array
 * is left to the caller.
 *
 * @param struct string_tokenizer* tokenizer
 *   The string tokenizer instance.
 *
 * @return struct json*
 *   Returns the decoded JSON object instance; otherwise, NULL.
 */
struct json* _decode_json_array(struct string_tokenizer* tokenizer);

/**
 * Decodes a JSON object value.
 *
 * An empty object, {}, decodes to the object without members that
 * json_empty_object() builds. A document that fails to decode frees the
 * members decoded so far before the NULL return, so no node of the partial
 * object is left to the caller.
 *
 * @param struct string_tokenizer* tokenizer
 *   The string tokenizer instance.
 *
 * @return struct json*
 *   Returns the decoded JSON object instance; otherwise, NULL.
 */
struct json* _decode_json_object(struct string_tokenizer* tokenizer);

#endif
