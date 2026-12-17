#include <stdlib.h>
#include <string.h>
#include "decoder.h"
#include "encoder.h"
#include "../include/json.h"

/**
 * {@inheritdoc}
 */
struct json *json_create(enum JSONDataType type, void *value) {
  // Allocate JSON object memory.
  size_t size = sizeof(struct json);
  struct json *json_object = (struct json *)malloc(size);
  if (json_object == NULL) {
    return NULL;
  }
  // Init JSON object properties.
  json_object->next = NULL;
  json_object->prev = NULL;
  json_object->type = type;
  json_object->key = NULL;
  json_object->value = value;
  // Return the JSON object.
  return json_object;
}

/**
 * {@inheritdoc}
 */
void json_destroy(struct json *object) {
  // Base case: if the object is NULL, nothing to do
  if (object == NULL) {
    // Uninitialized JSON object.
    return;
  }
  // Walk the object and its following siblings with a loop: a recursive
  // call per sibling would take one stack frame per element of the chain,
  // and a long chain, an array of a million elements for example, would
  // overflow the stack.
  struct json *current = object;
  while (current != NULL) {
    // Keep the following sibling before freeing this node.
    struct json *next_sibling = current->next;
    // Free the key if it's not NULL
    if (current->key != NULL) {
      free(current->key);
      current->key = NULL;
    }
    // Free the value if it's not NULL
    if (current->value != NULL) {
      // An object's or an array's value is the first node of its children
      // chain, so destroy the subtree recursively; freeing the first node
      // alone would leak every node below it. This recursion follows the
      // nesting depth, which stays small; the sibling walk is the loop.
      if (current->type == JSON_object || current->type == JSON_array) {
        json_destroy((struct json *)current->value);
      } else {
        // A string's, a number's or a boolean's value is one heap block,
        // so free it directly.
        free(current->value);
      }
      current->value = NULL;
    }
    // Free the object itself.
    free(current);
    // Move to the following sibling.
    current = next_sibling;
  }
}

/**
 * {@inheritdoc}
 */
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
 * {@inheritdoc}
 */
struct json *json_decode(const char *json_string) {
  // The tokenizer takes a mutable string and stores the pointer; give it a copy
  // of the input, so the caller's string is never written through.
  if (json_string == NULL) {
    return NULL;
  }
  char *json_string_copy = strdup(json_string);
  if (json_string_copy == NULL) {
    return NULL;
  }
  // Init the String Tokenizer instance.
  struct StringTokenizer *tokenizer = st_create(json_string_copy);
  if (tokenizer == NULL) {
    free(json_string_copy);
    return NULL;
  }
  // Try to decode the JSON string.
  struct json *json_object = _decode_json(tokenizer);
  // Free the tokenizer memory.
  st_destroy(tokenizer);
  // Free the copy of the input string.
  free(json_string_copy);
  // Return the decoded JSON object.
  return json_object;
}

/**
 * {@inheritdoc}
 */
char *json_encode(struct json *object) {
  // Init the String Tokenizer instance.
  struct StringTokenizer *tokenizer = st_create_empty(100);
  if (tokenizer == NULL) {
    return NULL;
  }
  // Try to encode the JSON object.
  if (_encode_json(object, tokenizer) == 0) {
    // Free the string buffer the tokenizer holds: st_destroy() frees the
    // instance only, and on this path no caller ever receives the buffer.
    free(tokenizer->string);
    // Free the tokenizer memory.
    st_destroy(tokenizer);
    return NULL;
  }
  char *json_string = tokenizer->string;
  // Free the tokenizer memory.
  st_destroy(tokenizer);
  // Return the decoded JSON object.
  return json_string;
}
