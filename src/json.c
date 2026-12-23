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

/** {@inheritdoc} */
struct json *json_create(enum json_type type, void *value) {
  // Allocate JSON object memory.
  struct json *json_object = allocator_allocate(1, sizeof(*json_object));
  if (json_object == NULL) {
    return NULL;
  }
  // Init JSON object properties.
  json_object->next = NULL;
  json_object->prev = NULL;
  json_object->type = type;
  json_object->key = NULL;
  json_object->value = value;
  json_object->last_child = NULL;
  // Return the JSON object.
  return json_object;
}

/**
 * Moves the children of a node into the chain of its siblings, right after it.
 *
 * It walks along the children to find the last one. So json_destroy() visits
 * each node twice at most, however deep the tree is.
 *
 * @param struct json *container
 *   The array or the object; it has no value afterwards.
 */
static void put_children_in_front(struct json *container) {
  struct json *first_child = (struct json *)container->value;
  if (first_child == NULL) {
    return;
  }
  struct json *last_child = first_child;
  while (last_child->next != NULL) {
    last_child = last_child->next;
  }
  last_child->next = container->next;
  container->next = first_child;
  container->value = NULL;
}

/** {@inheritdoc} */
void json_destroy(struct json *object) {
  // Base case: if the object is NULL, nothing to do
  if (object == NULL) {
    // Uninitialized JSON object.
    return;
  }
  // Walk all nodes with one loop. A call for each sibling or for each level
  // would take a stack frame each, and a long or a deep tree would use up the
  // stack.
  struct json *current = object;
  while (current != NULL) {
    if (current->type == JSON_OBJECT || current->type == JSON_ARRAY) {
      // The value is the first node of the children: they come next in the walk.
      put_children_in_front(current);
    } else {
      // A string's, a number's or a boolean's value is one heap block.
      allocator_free(current->value);
    }
    // Keep the next node before freeing this one.
    struct json *next_node = current->next;
    allocator_free(current->key);
    allocator_free(current);
    current = next_node;
  }
}

/** {@inheritdoc} */
void json_destroy_multiple(struct json **items, int size) {
  if (items == NULL || size <= 0) {
    return;
  }
  for (int i = 0; i < size; ++i) {
    if (items[i] != NULL) {
      json_destroy(items[i]);
      items[i] = NULL;
    }
  }
}

/**
 * Writes down why a text was refused, and finds the line and the column.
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
  size_t line = 1;
  size_t line_start = 0;
  for (size_t i = 0; i < decoder->tokenizer->position; ++i) {
    if (decoder->tokenizer->string[i] == '\n') {
      line++;
      line_start = i + 1;
    }
  }
  const size_t column = decoder->tokenizer->position - line_start + 1;
  json_set_error(error, decoder->reason, line, column);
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
  // The tokenizer takes a mutable string and stores the pointer; give it a copy
  // of the input, so the caller's string is never written through.
  char *json_string_copy = st_copy_string(json_string);
  if (json_string_copy == NULL) {
    json_set_error(error, missing_memory, 0, 0);
    return NULL;
  }
  // Init the String Tokenizer instance.
  struct string_tokenizer *tokenizer = st_create(json_string_copy);
  if (tokenizer == NULL) {
    json_set_error(error, missing_memory, 0, 0);
    allocator_free(json_string_copy);
    return NULL;
  }
  // Decode the text: one JSON value, and nothing else but white space.
  struct json_decoder decoder = {.tokenizer = tokenizer, .reason = NULL};
  struct json *json_object = json_decode_text(&decoder);
  if (json_object == NULL) {
    describe_refusal(&decoder, error);
  }
  st_destroy(tokenizer);
  allocator_free(json_string_copy);
  return json_object;
}

/** {@inheritdoc} */
char *json_encode(struct json *object) {
  // Init the String Tokenizer instance.
  struct string_tokenizer *tokenizer = st_create_empty(FIRST_TEXT_SIZE);
  if (tokenizer == NULL) {
    errno = ENOMEM;
    return NULL;
  }
  char *json_string = NULL;
  if (json_encode_value(object, tokenizer, 0) == 0) {
    // The text is the caller's from here on.
    json_string = tokenizer->string;
    tokenizer->string = NULL;
  }
  // Freeing can change errno, and the reason of a failure is there.
  const int reason = errno;
  allocator_free(tokenizer->string);
  st_destroy(tokenizer);
  errno = reason;
  return json_string;
}
