#include <math.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include "../include/json.h"

/**
 * Files that can't be read or written.
 */
#define MISSING_FILE "build/refusals_missing/file.json"

/**
 * A text with a value of every kind, and with escapes in a key and in a string.
 */
#define MIXED_TEXT "{\"a\\n\":\"b\\\"c\\u0001\",\"d\":[1,true,null,{},[],{\"e\":false}]}"

/**
 * The length of a string of control characters whose escapes make the text grow
 * several times, and the most allocations that a call here makes.
 */
#define LONG_STRING_LENGTH 1000
#define GREATEST_CALL_COUNT 40

/**
 * The greatest length of the string before the other values. The first block of a
 * text is shorter, so there is a length for each part of the text that makes just
 * this part ask for more room.
 */
#define GREATEST_FIRST_LENGTH 120

/**
 * Prints whether the library refused a call.
 *
 * The line goes to the standard error, where the messages of a library go too. On
 * the standard output it could be written over one of them, because each stream
 * has its own place in the file.
 *
 * @param const char *name
 *   What the call is.
 * @param int is_refused
 *   1 when it was refused, otherwise 0.
 */
static void print_refusal(const char *name, int is_refused) {
  fprintf(stderr, "%s: %s\n", name, (is_refused == 1) ? "refused" : "accepted");
}

/**
 * Decodes texts with every mistake that the library knows.
 */
static void refuse_texts(void) {
  char deep_text[JSON_MAX_DEPTH + 2];
  memset(deep_text, '[', JSON_MAX_DEPTH + 1);
  deep_text[JSON_MAX_DEPTH + 1] = '\0';
  const char *texts[] = {
    NULL, "", "tru", deep_text, "\"a", "\"\t\"", "\"\\x\"", "\"\\u12g4\"", "\"\\u0000\"", "\"\\ud83d\"", "\"\\ude00\"", "\"\\ud83d\\u12g4\"", "\"\\ud83d\\u0041\"",
    "1.2.3", "1e999", "[1", "[1,", "{\"a\":1", "{a", "{\"a\" 1", "{\"a\":", "1 2"
  };
  for (size_t i = 0; i < sizeof(texts) / sizeof(texts[0]); i++) {
    struct json_error error = {.line = 0, .column = 0, .reason = ""};
    struct json *tree = json_decode_with_error(texts[i], &error);
    print_refusal(error.reason, tree == NULL);
    json_destroy(tree);
  }
}

/**
 * Prints whether the library refused to encode a tree, and frees the tree.
 *
 * @param const char *name
 *   What the tree is.
 * @param struct json *tree
 *   The tree.
 */
static void print_encoding(const char *name, struct json *tree) {
  char *text = json_encode(tree);
  print_refusal(name, text == NULL);
  allocator_free(text);
  json_destroy(tree);
}

/**
 * Encode a tree that is too deep, and no tree.
 */
static void refuse_trees(void) {
  print_encoding("json_encode() without a node", NULL);
  struct json *tree = json_array();
  int refused_count = 0;
  for (size_t level = 0; level < JSON_MAX_DEPTH; level++) {
    struct json *outer = json_array();
    refused_count += json_array_add(outer, tree);
    tree = outer;
  }
  print_refusal("a tree with one level too many", refused_count);
  print_encoding("json_encode() of a tree with one level too many", tree);
}

/**
 * Save and open what can't be saved or opened.
 */
static void refuse_files(void) {
  int status = json_save(NULL, MISSING_FILE);
  print_refusal("json_save() without a node", status);
  struct json *list = json_array();
  status = json_save(list, MISSING_FILE);
  print_refusal("json_save() into a folder that isn't there", status);
  status = json_save(list, NULL);
  print_refusal("json_save() without a path", status);
  json_destroy(list);
  struct json *tree = json_open(MISSING_FILE);
  print_refusal("json_open() of a file that isn't there", tree == NULL);
  json_destroy(tree);
}

/**
 * Create nodes from values that JSON doesn't have, and add them where they can't go.
 */
static void refuse_building(void) {
  struct json *node = json_string(NULL);
  print_refusal("json_string() without a text", node == NULL);
  node = json_number(NAN);
  print_refusal("json_number() of NaN", node == NULL);
  node = json_string("one");
  int status = json_array_add(NULL, node);
  print_refusal("json_array_add() without an array", status);
  struct json *array = json_array();
  status = json_array_add(array, NULL);
  print_refusal("json_array_add() without a child", status);
  status = json_array_add(array, array);
  print_refusal("json_array_add() of an array to itself", status);
  node = json_string("two");
  status = json_object_add(array, "a", node);
  print_refusal("json_object_add() to an array", status);
  json_destroy(array);
  struct json *object = json_object();
  node = json_string("three");
  status = json_object_add(object, NULL, node);
  print_refusal("json_object_add() without a key", status);
  node = json_array();
  status = json_array_add(object, node);
  print_refusal("json_array_add() to an object", status);
  json_destroy(object);
}

/**
 * Searches for nodes that aren't there.
 */
static void refuse_searches(void) {
  struct json *tree = json_decode("{\"a\":[1],\"b\":null}");
  const struct json *found = json_find_node(NULL, "a", '.');
  print_refusal("json_find_node() without a node", found == NULL);
  found = json_find_node(tree, "c", '.');
  print_refusal("json_find_node() of a key that isn't there", found == NULL);
  found = json_find_node(tree, "b.c", '.');
  print_refusal("json_find_node() below null", found == NULL);
  found = json_find_node(tree, "", '.');
  print_refusal("json_find_node() with an empty path", found == NULL);
  found = json_find_node_by_index(NULL, 0);
  print_refusal("json_find_node_by_index() without a node", found == NULL);
  struct json *list = json_get_array(tree, "a");
  found = json_find_node_by_index(list, 1);
  print_refusal("json_find_node_by_index() behind the last element", found == NULL);
  found = json_find_node_by_index(tree, 0);
  print_refusal("json_find_node_by_index() in an object", found == NULL);
  found = json_get_array(tree, "b");
  print_refusal("json_get_array() of null", found == NULL);
  found = json_get_object(tree, "a");
  print_refusal("json_get_object() of an array", found == NULL);
  json_destroy(tree);
}

/**
 * Reads numbers that aren't there, or that don't fit.
 */
static void refuse_numbers(void) {
  double number = 0.0;
  int whole_number = 0;
  int status = json_node_to_double(NULL, &number);
  print_refusal("json_node_to_double() without a node", status);
  struct json *node = json_string("one");
  status = json_node_to_double(node, &number);
  print_refusal("json_node_to_double() of a text", status);
  status = json_node_to_int(node, &whole_number);
  print_refusal("json_node_to_int() of a text", status);
  status = json_node_to_bool(node, &whole_number);
  print_refusal("json_node_to_bool() of a text", status);
  json_destroy(node);
  node = json_number(1e10);
  status = json_node_to_int(node, &whole_number);
  print_refusal("json_node_to_int() of a number that is too large", status);
  const char *characters = json_node_to_text(node);
  print_refusal("json_node_to_text() of a number", characters == NULL);
  json_destroy(node);
  char text[1] = "";
  status = json_error_text(NULL, text, sizeof(text));
  print_refusal("json_error_text() without an error", status);
}

/**
 * Build a tree with a node of each type, as far as there is memory.
 *
 * @return int
 *   0 when all were built; otherwise 1.
 */
static int build_trees(void) {
  struct json *object = json_object();
  struct json *text = json_string("a");
  int refused_count = json_object_add(object, "text", text);
  struct json *number = json_number(1);
  refused_count += json_object_add(object, "number", number);
  struct json *truth = json_bool(1);
  refused_count += json_object_add(object, "truth", truth);
  struct json *array = json_array();
  struct json *nothing = json_null();
  refused_count += json_array_add(array, nothing);
  refused_count += json_object_add(object, "array", array);
  struct json *decoded = json_decode(MIXED_TEXT);
  refused_count += json_object_add(object, "decoded", decoded);
  json_destroy(object);
  return (refused_count == 0) ? 0 : 1;
}

/**
 * Build trees, and let each allocation fail once.
 *
 * @param struct allocator_counter *counter
 *   The counter behind the allocator.
 */
static void refuse_trees_without_memory(struct allocator_counter *counter) {
  size_t refused_count = 0;
  int status = 1;
  // A library that always refuses must not keep this program from its end.
  while (status != 0 && refused_count < GREATEST_CALL_COUNT) {
    allocator_counter_fail_once(counter, refused_count + 1);
    status = build_trees();
    allocator_counter_fail_none(counter);
    refused_count += (size_t)status;
  }
  fprintf(stderr, "Building trees was refused at each of %zu allocations.\n", refused_count);
}

/**
 * Encodes a tree, and lets each allocation fail once.
 *
 * @param struct allocator_counter *counter
 *   The counter behind the allocator.
 * @param struct json *tree
 *   The tree.
 *
 * @return size_t
 *   How many of the first GREATEST_CALL_COUNT allocations were needed.
 */
static size_t refuse_texts_without_memory(struct allocator_counter *counter, struct json *tree) {
  size_t refused_count = 0;
  for (size_t i = 1; i <= GREATEST_CALL_COUNT; i++) {
    allocator_counter_fail_once(counter, i);
    char *text = json_encode(tree);
    allocator_counter_fail_none(counter);
    refused_count += (text == NULL);
    allocator_free(text);
  }
  return refused_count;
}

/**
 * Encodes trees, and lets each allocation fail once, wherever the text grows.
 *
 * @param struct allocator_counter *counter
 *   The counter behind the allocator.
 */
static void refuse_encoding_without_memory(struct allocator_counter *counter) {
  char string[LONG_STRING_LENGTH + 1];
  memset(string, '\1', LONG_STRING_LENGTH);
  string[LONG_STRING_LENGTH] = '\0';
  struct json *node = json_string(string);
  size_t refused_count = refuse_texts_without_memory(counter, node);
  json_destroy(node);
  // The string before the other values gets shorter by one character each time.
  for (size_t length = GREATEST_FIRST_LENGTH; length > 0; length--) {
    string[length] = '\0';
    memset(string, 'a', length);
    struct json *array = json_array();
    struct json *text = json_string(string);
    (void)json_array_add(array, text); // Here is memory enough, and so it is in the next one.
    struct json *decoded = json_decode(MIXED_TEXT);
    (void)json_array_add(array, decoded);
    refused_count += refuse_texts_without_memory(counter, array);
    json_destroy(array);
  }
  fprintf(stderr, "Encoding was refused at each of %zu allocations.\n", refused_count);
}

/**
 * Makes calls that the library must refuse, and prints whether they were refused.
 *
 * The standard error goes where the standard output goes, and what comes there is
 * compared with tests/expected/refusals.txt. So a message of the library is seen,
 * wherever it was printed.
 *
 * @return int
 *   EXIT_SUCCESS, or EXIT_FAILURE when the test can't start.
 */
int main(void) {
  static struct allocator_counter counter;
  const FILE *errors = freopen("/dev/stdout", "a", stderr);
  if (errors == NULL || allocator_counter_start(&counter, NULL) != 0) {
    return EXIT_FAILURE;
  }
  const struct allocator counting_allocator = allocator_counter_functions(&counter);
  if (allocator_set(&counting_allocator) != 0) {
    return EXIT_FAILURE;
  }
  refuse_texts();
  refuse_trees();
  refuse_files();
  refuse_building();
  refuse_searches();
  refuse_numbers();
  refuse_trees_without_memory(&counter);
  refuse_encoding_without_memory(&counter);
  return EXIT_SUCCESS;
}
