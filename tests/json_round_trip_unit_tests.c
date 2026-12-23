#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <prng.h>
#include <test.h>
#include "../include/json.h"
#include "json_round_trip_unit_tests.h"

/**
 * The generator of the random numbers, and its start. It draws the same documents
 * and inputs in every run, so a failure comes back.
 */
static struct prng generator;
#define RANDOM_SEED 1

/**
 * The document string alphabet: printable ASCII 0x20 to 0x7E, with the quote
 * and the backslash, which the encoder writes as escapes.
 */
static const char document_alphabet[] = " !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ[\\]^_`abcdefghijklmnopqrstuvwxyz{|}~";

/**
 * The pool of tricky finite doubles the random numbers draw from: the two
 * zeroes, the whole numbers, one tenth, which the encoder writes with its
 * full precision, and the two exponent forms. The encoder refuses NaN and
 * infinity (RFC 8259, section 6), so no generated number is one of them.
 */
static const double number_pool[] = {0.0, -0.0, 1.0, -1.0, 0.5, 0.1, 2.5, 100.0, 1e300, 1e-300};

/**
 * The powers of ten the random numbers divide by: 10 to the power 0 to 6.
 */
static const unsigned long long decimal_divisors[] = {1ULL, 10ULL, 100ULL, 1000ULL, 10000ULL, 100000ULL, 1000000ULL};

/**
 * The greatest length a document string reaches.
 */
static const size_t max_document_string_length = 8;

/**
 * The greatest depth a document's containers reach: the root plus three
 * levels below it.
 */
static const size_t max_depth = 4;

/**
 * The greatest number of children a container holds.
 */
static const size_t max_children = 3;

/**
 * The number of random valid documents the round-trip check runs.
 */
static const size_t document_count = 50;

/**
 * The number of random inputs the random-input check runs.
 */
static const size_t input_count = 200;

/**
 * The greatest length a random input reaches.
 */
static const size_t max_input_length = 80;

/**
 * The JSON whitespace characters: space, tab, line feed and carriage return
 * (RFC 8259, section 2), the characters a JSON text may carry around its one
 * value.
 */
static const char json_whitespace[] = {' ', '\t', '\n', '\r'};

/**
 * The number of JSON whitespace characters.
 */
static const size_t json_whitespace_count = sizeof(json_whitespace) / sizeof(json_whitespace[0]);

/**
 * The trailing character's range: printable ASCII 0x21 to 0x7E, space
 * (0x20), the only printable whitespace, excluded.
 */
static const size_t trailing_character_count = 94;

/**
 * The buffer sizes the generated text is built in. Enum constants, so the
 * buffers are fixed-size arrays: the build's -Wvla flag refuses
 * variable-length ones.
 */
enum round_trip_buffer_size {
  /**
   * The buffer of a document string: the greatest length of 8 characters
   * plus the terminating NUL.
   */
  DOCUMENT_STRING_BUFFER = 9,

  /**
   * The buffer of a random input: the greatest length of 80 characters plus
   * the terminating NUL.
   */
  RANDOM_INPUT_BUFFER = 81
};

/**
 * Checks whether a character is a digit.
 *
 * @param const char character
 *   The character to check.
 *
 * @return int
 *   Returns 1 if the character is one of '0' to '9', otherwise 0.
 */
static int is_digit(const char character) {
  if (character >= '0' && character <= '9') {
    return 1;
  }
  return 0;
}

/**
 * Fills a buffer with a random document string's text.
 *
 * The text is 0 to max_document_string_length characters of the document
 * alphabet. The round-trip reads it back unchanged.
 *
 * @param char *text
 *   The buffer to fill; at least DOCUMENT_STRING_BUFFER bytes.
 */
static void fill_document_string(char *text) {
  // The text's length: 0 to the greatest length.
  const size_t length = (size_t)prng_next_below(&generator, max_document_string_length + 1);
  // The alphabet's length, without the closing NUL.
  const size_t alphabet_length = sizeof(document_alphabet) - 1;
  // Loop through the characters.
  for (size_t i = 0; i < length; ++i) {
    // The next alphabet character.
    const size_t position = (size_t)prng_next_below(&generator, alphabet_length);
    text[i] = document_alphabet[position];
  }
  // End the text.
  text[length] = '\0';
}

/**
 * Builds a random string node.
 *
 * @return struct json*
 *   Returns the string node, or NULL when the allocation fails.
 */
static struct json *build_random_string(void) {
  // The string's text.
  char text[DOCUMENT_STRING_BUFFER];
  fill_document_string(text);
  return json_string(text);
}

/**
 * Draws a random finite double.
 *
 * Every third number comes from the pool of tricky values; the rest are a
 * random integer from 0 to 9999 divided by a power of ten from 1 to
 * 1000000, with a random sign. The encoder writes any finite double with
 * 17 significant digits, which reads back bit for bit, so every drawn
 * number round-trips through its text.
 *
 * @return double
 *   Returns the drawn number.
 */
static double build_random_number(void) {
  // Every third number comes from the pool.
  if (prng_next_below(&generator, 3) == 0) {
    // The pool's size.
    const size_t pool_count = sizeof(number_pool) / sizeof(number_pool[0]);
    // The drawn pool entry.
    const size_t pool_position = (size_t)prng_next_below(&generator, pool_count);
    return number_pool[pool_position];
  }
  // Otherwise a random integer over a power of ten.
  // The numerator: 0 to 9999.
  const size_t numerator = (size_t)prng_next_below(&generator, 10000);
  // The exponent's power: 0 to 6.
  const size_t exponent = (size_t)prng_next_below(&generator, 7);
  // The divisor as a double.
  const double divisor = (double)decimal_divisors[exponent];
  // The numerator as a double.
  double number = (double)numerator;
  // Divide by the power of ten.
  number = number / divisor;
  // Give the number a random sign.
  if (prng_next_below(&generator, 2) == 0) {
    number = -number;
  }
  return number;
}

/**
 * Builds a random leaf node: a string, a number, a boolean, or null.
 *
 * @return struct json*
 *   Returns the leaf node, or NULL when the allocation fails.
 */
static struct json *build_random_leaf(void) {
  // The leaf's kind: string, number, boolean, or null.
  const size_t kind = (size_t)prng_next_below(&generator, 4);
  if (kind == 0) {
    return build_random_string();
  }
  if (kind == 1) {
    // The number node carries one heap double.
    const double number = build_random_number();
    return json_number(number);
  }
  if (kind == 2) {
    // The boolean node carries one heap int.
    const int flag = (int)prng_next_below(&generator, 2);
    return json_bool(flag);
  }
  return json_null();
}

/**
 * The container builders draw their children with build_random_node(), and
 * build_random_node() picks the container kinds, so the two call each other
 * across the file; the prototypes below bridge the definitions further down.
 */

/**
 * Builds a random array node with children one level down.
 *
 * @param const size_t remaining_depth
 *   The depth the children build at.
 *
 * @return struct json*
 *   Returns the array node, or NULL when an allocation fails.
 */
static struct json *build_random_array(const size_t remaining_depth);

/**
 * Builds a random object node with members one level down.
 *
 * @param const size_t remaining_depth
 *   The depth the members' values build at.
 *
 * @return struct json*
 *   Returns the object node, or NULL when an allocation fails.
 */
static struct json *build_random_object(const size_t remaining_depth);

/**
 * Builds a random node of the document.
 *
 * A node at the bottom of the depth is a leaf: a string, a number, a
 * boolean, or null. A node above it is an array, an object, or a leaf one
 * level up, so every shape appears inside the document's bounds.
 *
 * @param const size_t remaining_depth
 *   The depth left below this node.
 *
 * @return struct json*
 *   Returns the node, or NULL when an allocation fails.
 */
static struct json *build_random_node(const size_t remaining_depth) {
  // A leaf at the bottom of the depth.
  if (remaining_depth == 0) {
    return build_random_leaf();
  }
  // The node's kind: an array, an object, or a leaf one level up.
  const size_t kind = (size_t)prng_next_below(&generator, 6);
  if (kind <= 1) {
    return build_random_array(remaining_depth - 1);
  }
  if (kind <= 3) {
    return build_random_object(remaining_depth - 1);
  }
  return build_random_leaf();
}

/**
 * Builds a random array node.
 *
 * The array holds 0 to max_children elements, each one level down, so the
 * empty array appears too. At depth 0 it is always empty. A failed element
 * build fails the whole array, and the caller destroys what it built.
 *
 * @param const size_t remaining_depth
 *   The depth the elements build at.
 *
 * @return struct json*
 *   Returns the array node, or NULL when an allocation fails.
 */
static struct json *build_random_array(const size_t remaining_depth) {
  // The array container, without elements.
  struct json *array = json_array();
  if (array == NULL) {
    return NULL;
  }
  // No element fits below the last level.
  if (remaining_depth == 0) {
    return array;
  }
  // The element count: 0 to the greatest count.
  const size_t children = (size_t)prng_next_below(&generator, max_children + 1);
  // Loop through the elements.
  for (size_t i = 0; i < children; ++i) {
    // Build the element one level down.
    struct json *child = build_random_node(remaining_depth);
    if (child == NULL) {
      // The failed element build fails the array.
      json_destroy(array);
      return NULL;
    }
    // Link the element; the container takes ownership of it.
    if (json_push(array, child) != 0) {
      json_destroy(child);
      json_destroy(array);
      return NULL;
    }
  }
  return array;
}

/**
 * Builds a random object node.
 *
 * The object holds 0 to max_children members, so the empty object appears
 * too. The keys 'k0' to 'k2' are unique within the object, so the decoder
 * keeps every member. A member's value is a nested container when the depth
 * allows, else a string or a number. A failed member build fails the whole
 * object.
 *
 * @param const size_t remaining_depth
 *   The depth the members' values build at.
 *
 * @return struct json*
 *   Returns the object node, or NULL when an allocation fails.
 */
static struct json *build_random_object(const size_t remaining_depth) {
  // The object container, without members.
  struct json *object = json_empty_object();
  if (object == NULL) {
    return NULL;
  }
  // The member count: 0 to the greatest count.
  const size_t members = (size_t)prng_next_below(&generator, max_children + 1);
  // Loop through the members.
  for (size_t i = 0; i < members; ++i) {
    // The member's key: 'k' plus the index's digit.
    char key[] = "k0";
    key[1] = (char)('0' + i);
    // The member: a nested container, a string, or a number.
    struct json *member = NULL;
    if (remaining_depth > 0 && prng_next_below(&generator, 3) == 0) {
      // The value: a nested container one level down.
      struct json *value = build_random_node(remaining_depth);
      if (value == NULL) {
        // The failed value build fails the object.
        json_destroy(object);
        return NULL;
      }
      member = json_object(key, value);
    } else if (prng_next_below(&generator, 2) == 0) {
      // The value: a string.
      char text[DOCUMENT_STRING_BUFFER];
      fill_document_string(text);
      member = json_object_string(key, text);
    } else {
      // The value: a number.
      const double number = build_random_number();
      member = json_object_number(key, number);
    }
    if (member == NULL) {
      // The failed member build fails the object.
      json_destroy(object);
      return NULL;
    }
    // Link the member; the container takes ownership of it.
    if (json_push(object, member) != 0) {
      json_destroy(member);
      json_destroy(object);
      return NULL;
    }
  }
  return object;
}

/**
 * Fills a buffer with a random input string.
 *
 * The input is 0 to max_input_length characters of printable ASCII
 * 0x20 to 0x7E, quotes and backslashes included: the input must exercise
 * the decoder's whole grammar, valid runs and invalid ones alike.
 *
 * @param char *input
 *   The buffer to fill; at least RANDOM_INPUT_BUFFER bytes.
 */
static void fill_random_input(char *input) {
  // The input's length: 0 to the greatest length.
  const size_t length = (size_t)prng_next_below(&generator, max_input_length + 1);
  // The printable ASCII range's size: 0x20 to 0x7E.
  const size_t printable_count = 95;
  // Loop through the characters.
  for (size_t i = 0; i < length; ++i) {
    // The character's offset into the range.
    const size_t offset = (size_t)prng_next_below(&generator, printable_count);
    input[i] = (char)(0x20 + offset);
  }
  // End the input.
  input[length] = '\0';
}

/**
 * Checks that one document's encoded text round-trips through its tree.
 *
 * The check decodes the text back to a tree, encodes that tree again, and
 * requires the second encoding to be byte for byte the same text, the
 * round-trip the issue asks for. The check then destroys the tree and frees
 * the second text, so the memory checks that run the tests fail the run
 * while any block leaks.
 *
 * @param const char *encoded
 *   The document's encoded text.
 * @param const size_t number
 *   The document's number in the run, for the error messages.
 *
 * @return int
 *   EXIT_SUCCESS if the text round-trips, otherwise EXIT_FAILURE.
 */
static int check_encoded_text_round_trips(const char *encoded, const size_t number) {
  // Decode the text back to a tree.
  struct json *decoded = json_decode(encoded);
  if (decoded == NULL) {
    fprintf(stderr, "Error: the random document %zu's text failed to decode.\n", number);
    return EXIT_FAILURE;
  }
  // Encode the decoded tree again.
  char *reencoded = json_encode(decoded);
  if (reencoded == NULL) {
    fprintf(stderr, "Error: the random document %zu's decoded tree failed to re-encode.\n", number);
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  // The second encoding must be the same text as the first.
  if (strcmp(reencoded, encoded) != 0) {
    fprintf(stderr, "Error: the random document %zu round-tripped to '%s'; expected '%s'.\n", number, reencoded, encoded);
    allocator_free(reencoded);
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  // Clean up: destroy the tree and free the second text.
  json_destroy(decoded);
  allocator_free(reencoded);
  return EXIT_SUCCESS;
}

/**
 * Checks that one document followed by a random printable character other
 * than whitespace is refused.
 *
 * A JSON text is one value (RFC 8259, section 2): the document's text with
 * one more character after it is not JSON, and json_decode() must refuse it
 * by returning NULL, instead of dropping the character and returning the
 * document's tree. The one exception is a digit drawn for a document whose
 * text ends in a digit: the two digits can form one number, as "1" and '5'
 * make "15", and the decode may return that number's tree. Every other
 * character cannot merge with the text, and the decode must refuse it.
 *
 * @param const char *encoded
 *   The document's encoded text.
 * @param const size_t number
 *   The document's number in the run, for the error messages.
 *
 * @return int
 *   EXIT_SUCCESS if the text is refused, otherwise EXIT_FAILURE.
 */
static int check_trailing_character_is_refused(const char *encoded, const size_t number) {
  // The appended character: printable ASCII 0x21 to 0x7E, space excluded.
  const char trailing = (char)(0x21 + prng_next_below(&generator, trailing_character_count));
  // The document's text's length, never zero: every tree encodes to at
  // least one character.
  const size_t encoded_length = strlen(encoded);
  // The text with the character appended: the text's length, plus the
  // character and the closing NUL.
  char *padded = allocator_allocate(encoded_length + 2, sizeof(char));
  if (padded == NULL) {
    fprintf(stderr, "Error: the random document %zu's padded text failed to allocate.\n", number);
    return EXIT_FAILURE;
  }
  // Copy the text, append the character, and end the text.
  memcpy(padded, encoded, encoded_length);
  padded[encoded_length] = trailing;
  padded[encoded_length + 1] = '\0';
  // A digit drawn for a text ending in a digit can merge with it into one
  // number, as "1" and '5' make "15": the decode is not required to refuse
  // that text. Every other appended character is text after the value.
  const int merges_into_a_number = is_digit(encoded[encoded_length - 1]) && is_digit(trailing);
  if (merges_into_a_number == 0) {
    // Decode the text with the trailing character; the decode must refuse it.
    struct json *decoded = json_decode(padded);
    if (decoded != NULL) {
      // The text decoded; free the tree it decoded, so the run reports the
      // failure and leaks nothing of its own.
      json_destroy(decoded);
      fprintf(stderr, "Error: the random document %zu's text with the trailing character '%c' decoded.\n", number, trailing);
      allocator_free(padded);
      return EXIT_FAILURE;
    }
  }
  // Clean up the padded text.
  allocator_free(padded);
  return EXIT_SUCCESS;
}

/**
 * Checks that one document with whitespace before and after it decodes to
 * the same text.
 *
 * A JSON text is one value with optional whitespace around it: space, tab,
 * line feed and carriage return (RFC 8259, section 2). The check builds the
 * document's text with one random whitespace character before it and one
 * after, decodes it, and requires the decoded tree to encode back to the
 * document's text: the whitespace changes nothing about the value. The
 * check then destroys the tree and frees both texts, so the memory checks
 * that run the tests fail the run while any block leaks.
 *
 * @param const char *encoded
 *   The document's encoded text.
 * @param const size_t number
 *   The document's number in the run, for the error messages.
 *
 * @return int
 *   EXIT_SUCCESS if the padded text decodes to the same text, otherwise
 *   EXIT_FAILURE.
 */
static int check_whitespace_padding_decodes_to_the_same_text(const char *encoded, const size_t number) {
  // The whitespace character before the text and the one after it, drawn
  // from the four JSON whitespace characters (RFC 8259, section 2).
  const char before = json_whitespace[prng_next_below(&generator, json_whitespace_count)];
  const char after = json_whitespace[prng_next_below(&generator, json_whitespace_count)];
  // The document's text's length.
  const size_t encoded_length = strlen(encoded);
  // The padded text: the text's length, plus the two whitespace characters
  // and the closing NUL.
  char *padded = allocator_allocate(encoded_length + 3, sizeof(char));
  if (padded == NULL) {
    fprintf(stderr, "Error: the random document %zu's padded text failed to allocate.\n", number);
    return EXIT_FAILURE;
  }
  // Build the padded text: the whitespace character, the text, the
  // whitespace character, and the closing NUL.
  padded[0] = before;
  memcpy(padded + 1, encoded, encoded_length);
  padded[encoded_length + 1] = after;
  padded[encoded_length + 2] = '\0';
  // Decode the padded text; the decode must succeed.
  struct json *decoded = json_decode(padded);
  if (decoded == NULL) {
    fprintf(stderr, "Error: the random document %zu's text with whitespace around it failed to decode.\n", number);
    allocator_free(padded);
    return EXIT_FAILURE;
  }
  // The decoded tree must encode.
  char *reencoded = json_encode(decoded);
  if (reencoded == NULL) {
    fprintf(stderr, "Error: the random document %zu's decoded tree failed to encode.\n", number);
    json_destroy(decoded);
    allocator_free(padded);
    return EXIT_FAILURE;
  }
  // The re-encoding must be the same text as the document's.
  if (strcmp(reencoded, encoded) != 0) {
    fprintf(stderr, "Error: the random document %zu's text with whitespace around it decoded to '%s'; expected '%s'.\n", number, reencoded, encoded);
    allocator_free(reencoded);
    json_destroy(decoded);
    allocator_free(padded);
    return EXIT_FAILURE;
  }
  // Clean up: destroy the tree and free the texts.
  json_destroy(decoded);
  allocator_free(reencoded);
  allocator_free(padded);
  return EXIT_SUCCESS;
}

/**
 * Checks that one random document round-trips through its text.
 *
 * The check builds the document and encodes it, then checks the three
 * properties a JSON text must keep: its text round-trips through a decode
 * and an encode; its text with one random printable character other than
 * whitespace appended is refused; and its text with whitespace before and
 * after it decodes to the same text. The check then destroys the document
 * and frees its text, so the memory checks that run the tests fail the run
 * while any block leaks.
 *
 * @param const size_t number
 *   The document's number in the run, for the error messages.
 *
 * @return int
 *   EXIT_SUCCESS if the document round-trips, otherwise EXIT_FAILURE.
 */
static int check_one_random_document(const size_t number) {
  // Build the document.
  struct json *document = build_random_node(max_depth);
  if (document == NULL) {
    fprintf(stderr, "Error: the random document %zu failed to build.\n", number);
    return EXIT_FAILURE;
  }
  // Encode the document.
  char *encoded = json_encode(document);
  if (encoded == NULL) {
    fprintf(stderr, "Error: the random document %zu failed to encode.\n", number);
    json_destroy(document);
    return EXIT_FAILURE;
  }
  // The document's text must round-trip through a decode and an encode.
  if (check_encoded_text_round_trips(encoded, number) == EXIT_FAILURE) {
    json_destroy(document);
    allocator_free(encoded);
    return EXIT_FAILURE;
  }
  // The document's text followed by one random printable character other
  // than whitespace must be refused.
  if (check_trailing_character_is_refused(encoded, number) == EXIT_FAILURE) {
    json_destroy(document);
    allocator_free(encoded);
    return EXIT_FAILURE;
  }
  // The document's text with whitespace before and after it must decode to
  // the same text.
  if (check_whitespace_padding_decodes_to_the_same_text(encoded, number) == EXIT_FAILURE) {
    json_destroy(document);
    allocator_free(encoded);
    return EXIT_FAILURE;
  }
  // Clean up: destroy the document and free its text.
  json_destroy(document);
  allocator_free(encoded);
  return EXIT_SUCCESS;
}

/**
 * Checks that random valid documents round-trip through their text.
 *
 * The check runs document_count documents, each a random tree within the
 * depth, width and string-length bounds: nested objects and arrays, arrays
 * of objects, and every value type appear inside them.
 *
 * @return int
 *   EXIT_SUCCESS if every document round-trips, otherwise EXIT_FAILURE.
 */
static int check_round_trip_of_random_documents(void) {
  // Loop through the documents.
  for (size_t i = 0; i < document_count; ++i) {
    // The document's number in the run.
    const size_t number = i;
    if (check_one_random_document(number) == EXIT_FAILURE) {
      return EXIT_FAILURE;
    }
  }
  // Print results.
  printf("%zu random documents encoded, decoded and encoded back to the same text.\n", document_count);
  return EXIT_SUCCESS;
}

/**
 * Checks that one random input is refused or decodes to a stable tree.
 *
 * The decode of any input must not crash, and it may refuse the input by
 * returning NULL. A tree that decodes must encode, the encoding must decode
 * back to a tree, and that tree must encode back to the same text: the
 * decoded tree is stable under another round-trip. The check then destroys
 * both trees and frees both texts, so the memory checks that run the tests
 * fail the run while any block leaks.
 *
 * @param const char *input
 *   The random input text; a NUL-terminated printable-ASCII string.
 * @param size_t *accepted_count
 *   The number of inputs that were JSON. This one is added when it is.
 *
 * @return int
 *   EXIT_SUCCESS if the input is refused or its tree is stable, otherwise
 *   EXIT_FAILURE.
 */
static int check_one_random_input(const char *input, size_t *accepted_count) {
  // Decode the input; the decode may refuse it.
  struct json *decoded = json_decode(input);
  if (decoded == NULL) {
    // The decode refused the input: nothing else to check.
    return EXIT_SUCCESS;
  }
  *accepted_count += 1;
  // The decoded tree must encode.
  char *encoded = json_encode(decoded);
  if (encoded == NULL) {
    fprintf(stderr, "Error: the tree decoded from '%s' failed to encode.\n", input);
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  // The encoded text must decode back to a tree.
  struct json *redecoded = json_decode(encoded);
  if (redecoded == NULL) {
    fprintf(stderr, "Error: the encoding '%s' of the input '%s' failed to decode.\n", encoded, input);
    allocator_free(encoded);
    json_destroy(decoded);
    return EXIT_FAILURE;
  }
  // The re-decoded tree must encode again.
  char *reencoded = json_encode(redecoded);
  if (reencoded == NULL) {
    fprintf(stderr, "Error: the input '%s' decoded to a tree that failed to re-encode.\n", input);
    allocator_free(encoded);
    json_destroy(decoded);
    json_destroy(redecoded);
    return EXIT_FAILURE;
  }
  // The second encoding must be the same text as the first.
  if (strcmp(reencoded, encoded) != 0) {
    fprintf(stderr, "Error: the input '%s' decoded to an unstable tree: '%s', not '%s'.\n", input, reencoded, encoded);
    allocator_free(encoded);
    allocator_free(reencoded);
    json_destroy(decoded);
    json_destroy(redecoded);
    return EXIT_FAILURE;
  }
  // Clean up: destroy both trees and free both texts.
  json_destroy(decoded);
  json_destroy(redecoded);
  allocator_free(encoded);
  allocator_free(reencoded);
  return EXIT_SUCCESS;
}

/**
 * Checks that random inputs are refused or decode to a stable tree.
 *
 * The check runs input_count inputs of printable ASCII, each at most
 * max_input_length characters. The decode of every input must not crash;
 * the inputs that decode must hold trees that survive another round-trip
 * unchanged.
 *
 * @return int
 *   EXIT_SUCCESS if every input is refused or stable, otherwise
 *   EXIT_FAILURE.
 */
static int check_random_inputs(void) {
  size_t accepted_count = 0;
  // Loop through the inputs.
  for (size_t i = 0; i < input_count; ++i) {
    // The input text.
    char input[RANDOM_INPUT_BUFFER];
    fill_random_input(input);
    if (check_one_random_input(input, &accepted_count) == EXIT_FAILURE) {
      return EXIT_FAILURE;
    }
  }
  // Print results.
  printf("%zu random inputs were refused or decoded to a stable tree.\n", input_count);
  return EXIT_SUCCESS;
}

/**
 * Checks random documents in which one character is another one: each is refused
 * or decodes to a stable tree.
 *
 * Hardly any input of random characters is JSON, and many of these are. Without
 * inputs of both kinds, the check says nothing.
 *
 * @return int
 *   EXIT_SUCCESS if every document is refused or stable, and both happened;
 *   otherwise EXIT_FAILURE.
 */
static int check_changed_documents(void) {
  size_t accepted_count = 0;
  for (size_t i = 0; i < input_count; ++i) {
    struct json *document = build_random_node(max_depth);
    char *text = json_encode(document);
    json_destroy(document);
    if (text == NULL) {
      return unit_test_report("json_encode()", 0, "a random document has a text");
    }
    // Any printable character takes the place of one in the text.
    const size_t length = strlen(text);
    const size_t place = (size_t)prng_next_below(&generator, length);
    text[place] = (char)(0x20 + prng_next_below(&generator, 95));
    const int status = check_one_random_input(text, &accepted_count);
    allocator_free(text);
    if (status == EXIT_FAILURE) {
      return EXIT_FAILURE;
    }
  }
  const int has_both = (accepted_count > 0 && accepted_count < input_count);
  return unit_test_report("json_decode()", has_both, "documents with one other character are refused or stable");
}

/** {@inheritdoc} */
int run_json_round_trip_unit_tests(void) {
  prng_seed(&generator, RANDOM_SEED);
  if (check_round_trip_of_random_documents() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_random_inputs() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_changed_documents() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
