// Calls the POSIX strdup function, which C11 does not declare.
#define _POSIX_C_SOURCE 200809L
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
 * Checks whether a character is JSON whitespace.
 *
 * JSON whitespace is space, tab, line feed and carriage return (RFC 8259,
 * section 2), the characters a JSON text may carry around its one value.
 *
 * @param const char character
 *   The character to check.
 *
 * @return int
 *   Returns 1 if the character is JSON whitespace, otherwise 0.
 */
static int is_json_whitespace(const char character) {
  if (character == ' ' || character == '\t' || character == '\n' || character == '\r') {
    return 1;
  }
  return 0;
}

/**
 * Moves the tokenizer past a run of JSON whitespace.
 *
 * The scan steps the tokenizer past every whitespace character it reports,
 * and it stops at the first character that is not whitespace or at the end
 * of the string, where st_current_token() returns the closing NUL.
 *
 * @param struct StringTokenizer *tokenizer
 *   The tokenizer moved past the run of whitespace.
 */
static void skip_json_whitespace(struct StringTokenizer *tokenizer) {
  // Get the current token in the tokenizer, the character the scan tests.
  char token = st_current_token(tokenizer);
  while (is_json_whitespace(token) != 0) {
    st_next_token(tokenizer);
    // Get the current token again, after the step.
    token = st_current_token(tokenizer);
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
  // A JSON text is one value with optional whitespace around it (RFC 8259,
  // section 2): skip the whitespace before the top-level value. An input
  // that holds only whitespace ends the skip at the end of the string,
  // where the decode below finds no value and returns NULL.
  skip_json_whitespace(tokenizer);
  // Try to decode the JSON string.
  struct json *json_object = _decode_json(tokenizer);
  // After the value, only whitespace may remain. Every decode path leaves
  // the tokenizer's position on the value's last character, so step past it
  // and skip the whitespace after the value.
  if (json_object != NULL) {
    st_next_token(tokenizer);
    skip_json_whitespace(tokenizer);
    // Any other character left means the text holds more than the one JSON
    // value: refuse the decode and free the tree, so the caller gets nothing
    // and nothing of the refused text is left allocated.
    if (st_current_token(tokenizer) != '\0') {
      json_destroy(json_object);
      json_object = NULL;
    }
  }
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
