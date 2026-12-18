// Calls the POSIX strdup function, which C11 does not declare.
#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strutils.h>
#include "print.h"

/**
 * {@inheritdoc}
 */
void json_string_print(const char* json_string) {
   // The tokenizer takes a mutable string and stores the pointer; give it a copy
   // of the input, so the caller's string is never written through.
   if (json_string == NULL) {
      return;
   }
   char* json_string_copy = strdup(json_string);
   if (json_string_copy == NULL) {
      return;
   }
   // Init the String Tokenizer instance.
   struct StringTokenizer *tokenizer = st_create(json_string_copy);
   if (tokenizer == NULL) {
      free(json_string_copy);
      return;
   }
   // Print the JSON file without spaces.
   char token = st_current_token(tokenizer);
   while (token != '\0') {
      // Print the current token/character.
      printf("%c", token);
      // Find the next valid token/character.
      st_next_token(tokenizer);
      // Get the next token/character.
      token = st_current_token(tokenizer);
   }
   // Free the tokenizer memory.
   st_destroy(tokenizer);
   // Free the copy of the input string.
   free(json_string_copy);
}

/**
 * {@inheritdoc}
 */
void json_object_print(struct json* object) {
   // Encode the JSON object.
   char* json_string = json_encode(object);
   if (json_string == NULL) {
      printf("Failed to encode JSON.\n");
      return;
   }
   // Print the JSON string.
   printf("Encode JSON: ");
   json_string_print(json_string);
   printf("\n");
   // Free JSOn string memory.
   free(json_string);
}
