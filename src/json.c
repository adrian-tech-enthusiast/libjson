/**
 * @file json.c
 * @brief Convert a text into a tree, and a tree into a text.
 */

#include <errno.h>
#include <allocator.h>
#include <strutils.h>
#include "decoder.h"
#include "encoder.h"
#include "error.h"

/**
 * The size of the block that a text begins with. It grows with the text.
 */
#define FIRST_TEXT_SIZE 100

/**
 * The reason when the memory is missing.
 */
static const char missing_memory[] = "the memory is missing";

/**
 * Write down why a text was refused, and where.
 *
 * @param const struct json_decoder *decoder
 *   The decoder, after a decoding that failed.
 * @param struct json_error *error
 *   Receives the reason and its place; NULL when the caller doesn't want it.
 */
static void describe_refusal(const struct json_decoder *decoder, struct json_error *error) {
  if (decoder->reason == NULL) {
    json_set_error(error, missing_memory, 0, 0);
    return;
  }

  json_set_error_in_text(error, decoder->reason, decoder->tokenizer->string, decoder->tokenizer->position);
}

/**
 * Decode a text that belongs to the library.
 *
 * @param char *text
 *   The text, which isn't empty.
 * @param struct json_error *error
 *   Receives the reason, only when the function gives NULL. It can be NULL.
 *
 * @return struct json*
 *   The tree. NULL when the text is refused or the memory is missing.
 */
static struct json *decode_own_text(char *text, struct json_error *error) {
  struct string_tokenizer *tokenizer = st_create(text);
  if (tokenizer == NULL) {
    json_set_error(error, missing_memory, 0, 0);
    return NULL;
  }

  struct json_decoder decoder = {.tokenizer = tokenizer, .reason = NULL};
  struct json *tree = json_decode_text(&decoder);
  if (tree == NULL) {
    describe_refusal(&decoder, error);
  }
  st_destroy(tokenizer);
  return tree;
}

/** {@inheritdoc} */
struct json *json_decode(const char *json_string) {
  return json_decode_with_error(json_string, NULL);
}

/** {@inheritdoc} */
struct json *json_decode_with_error(const char *json_string, struct json_error *error) {
  if (json_string == NULL) {
    json_set_error(error, "there is no text", 0, 0);
    return NULL;
  }
  // libstr makes no tokenizer for an empty text.
  if (json_string[0] == '\0') {
    json_set_error(error, JSON_MISSING_VALUE, 1, 1);
    return NULL;
  }

  // The tokenizer keeps the address of a text that may be written. So it gets a copy, and
  // the caller's text is never written through.
  char *copy = st_copy_string(json_string);
  if (copy == NULL) {
    json_set_error(error, missing_memory, 0, 0);
    return NULL;
  }
  struct json *tree = decode_own_text(copy, error);
  allocator_free(copy);
  return tree;
}

/**
 * Take the text out of a tokenizer, for the caller to free.
 *
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer. It has no text afterwards.
 *
 * @return char*
 *   The text.
 */
static char *take_text(struct string_tokenizer *tokenizer) {
  char *text = tokenizer->string;
  tokenizer->string = NULL;
  return text;
}

/** {@inheritdoc} */
char *json_encode(struct json *object) {
  struct string_tokenizer *tokenizer = st_create_empty(FIRST_TEXT_SIZE);
  if (tokenizer == NULL) {
    errno = ENOMEM;
    return NULL;
  }

  char *text = NULL;
  if (json_encode_value(object, tokenizer, 0) == 0) {
    text = take_text(tokenizer);
  }
  // Freeing can change errno, and the reason of a refusal is there.
  int reason = errno;
  allocator_free(tokenizer->string);
  st_destroy(tokenizer);
  errno = reason;
  return text;
}
