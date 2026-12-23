#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../include/json.h"
#include "json_builder_allocation_unit_tests.h"
#include "malloc_wrapper.h"

/**
 * These checks need the allocation wrapper, which only the build that defines
 * JSON_TEST_MALLOC_WRAPPER and links the test app with -Wl,--wrap=malloc and
 * -Wl,--wrap=st_copy_string provides; every other build compiles them away.
 */
#ifdef JSON_TEST_MALLOC_WRAPPER

/**
 * Check that json_number returns NULL when one of its allocations fails.
 *
 * The check counts the allocations of one successful call, checks the node
 * it builds, then fails each of those calls in turn and requires NULL back:
 * json_number writes the number through its malloc result, so an unchecked
 * allocation would crash the test app instead of failing cleanly.
 *
 * @return int
 *   EXIT_SUCCESS if every failing allocation returns NULL and the
 *   successful call builds the number node, otherwise EXIT_FAILURE.
 */
static int check_json_number_allocation_failures(void) {
  // Count the allocations of one successful call, no failing call armed.
  malloc_wrapper_reset();
  struct json *node = json_number(3.14);
  int allocation_count = malloc_wrapper_call_count();
  if (node == NULL) {
    fprintf(stderr, "Error: json_number returned NULL with no failing call.\n");
    return EXIT_FAILURE;
  }
  // Check the successful call still builds the number node under the wrapper.
  if (node->type != JSON_NUMBER || *(double *)node->value != 3.14) {
    fprintf(stderr, "Error: json_number did not build the number 3.14 node under the wrapper.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  json_destroy(node);

  // Fail each allocation in turn; json_number must return NULL every time.
  for (int call_to_fail = 1; call_to_fail <= allocation_count; ++call_to_fail) {
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(call_to_fail);
    struct json *failed_node = json_number(3.14);
    // Disarm the wrapper before reporting, so nothing else runs failed.
    malloc_wrapper_reset();
    if (failed_node != NULL) {
      fprintf(stderr, "Error: json_number returned a node with its %d-th allocation failing.\n", call_to_fail);
      json_destroy(failed_node);
      return EXIT_FAILURE;
    }
  }
  printf("json_number returned NULL for each of its %d allocations failing in turn.\n", allocation_count);
  return EXIT_SUCCESS;
}

/**
 * Check that json_bool returns NULL when one of its allocations fails.
 *
 * The check counts the allocations of one successful call, checks the node
 * it builds, then fails each of those calls in turn and requires NULL back:
 * json_bool writes the boolean through its malloc result, so an unchecked
 * allocation would crash the test app instead of failing cleanly.
 *
 * @return int
 *   EXIT_SUCCESS if every failing allocation returns NULL and the
 *   successful call builds the boolean node, otherwise EXIT_FAILURE.
 */
static int check_json_bool_allocation_failures(void) {
  // Count the allocations of one successful call, no failing call armed.
  malloc_wrapper_reset();
  struct json *node = json_bool(1);
  int allocation_count = malloc_wrapper_call_count();
  if (node == NULL) {
    fprintf(stderr, "Error: json_bool returned NULL with no failing call.\n");
    return EXIT_FAILURE;
  }
  // Check the successful call still builds the boolean node under the wrapper.
  if (node->type != JSON_BOOLEAN || *(int *)node->value != 1) {
    fprintf(stderr, "Error: json_bool did not build the boolean node under the wrapper.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  json_destroy(node);

  // Fail each allocation in turn; json_bool must return NULL every time.
  for (int call_to_fail = 1; call_to_fail <= allocation_count; ++call_to_fail) {
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(call_to_fail);
    struct json *failed_node = json_bool(1);
    // Disarm the wrapper before reporting, so nothing else runs failed.
    malloc_wrapper_reset();
    if (failed_node != NULL) {
      fprintf(stderr, "Error: json_bool returned a node with its %d-th allocation failing.\n", call_to_fail);
      json_destroy(failed_node);
      return EXIT_FAILURE;
    }
  }
  printf("json_bool returned NULL for each of its %d allocations failing in turn.\n", allocation_count);
  return EXIT_SUCCESS;
}

/**
 * Check that json_object returns NULL when one of its allocations fails.
 *
 * The check counts the allocations of one successful call, checks the node
 * it builds, then fails each of those calls in turn and requires NULL back:
 * json_object duplicates its key with st_copy_string, and the wrapper fails
 * st_copy_string calls too, so failing each call in turn runs every failure
 * path of the builder. The value is NULL on purpose: a JSON_OBJECT node
 * hands its value to json_destroy as the head of a children chain, so a
 * plain pointer there would make the check's own destroy misread it.
 *
 * @return int
 *   EXIT_SUCCESS if every failing allocation returns NULL and the
 *   successful call builds the object node, otherwise EXIT_FAILURE.
 */
static int check_json_object_allocation_failures(void) {
  // Count the allocations of one successful call, no failing call armed.
  malloc_wrapper_reset();
  struct json *node = json_object("key", NULL);
  int allocation_count = malloc_wrapper_call_count();
  if (node == NULL) {
    fprintf(stderr, "Error: json_object returned NULL with no failing call.\n");
    return EXIT_FAILURE;
  }
  // Check the successful call still builds the object node under the wrapper.
  if (node->type != JSON_OBJECT || node->key == NULL || node->value != NULL) {
    fprintf(stderr, "Error: json_object did not build the object node under the wrapper.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  // Check the key the node holds.
  if (strcmp(node->key, "key") != 0) {
    fprintf(stderr, "Error: json_object did not store the key under the wrapper.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  json_destroy(node);

  // Fail each allocation in turn; json_object must return NULL every time.
  for (int call_to_fail = 1; call_to_fail <= allocation_count; ++call_to_fail) {
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(call_to_fail);
    struct json *failed_node = json_object("key", NULL);
    // Disarm the wrapper before reporting, so nothing else runs failed.
    malloc_wrapper_reset();
    if (failed_node != NULL) {
      fprintf(stderr, "Error: json_object returned a node with its %d-th allocation failing.\n", call_to_fail);
      json_destroy(failed_node);
      return EXIT_FAILURE;
    }
  }
  printf("json_object returned NULL for each of its %d allocations failing in turn.\n", allocation_count);
  return EXIT_SUCCESS;
}

/**
 * Check that json_object_string returns NULL when one of its allocations fails.
 *
 * The check counts the allocations of one successful call, checks the node
 * it builds, then fails each of those calls in turn and requires NULL back:
 * the builder duplicates the key and the value with st_copy_string, and the
 * wrapper fails st_copy_string calls too, so failing each call in turn runs
 * every failure path of the builder.
 *
 * @return int
 *   EXIT_SUCCESS if every failing allocation returns NULL and the
 *   successful call builds the string object node, otherwise EXIT_FAILURE.
 */
static int check_json_object_string_allocation_failures(void) {
  // Count the allocations of one successful call, no failing call armed.
  malloc_wrapper_reset();
  struct json *node = json_object_string("key", "value");
  int allocation_count = malloc_wrapper_call_count();
  if (node == NULL) {
    fprintf(stderr, "Error: json_object_string returned NULL with no failing call.\n");
    return EXIT_FAILURE;
  }
  // Check the successful call still builds the string object node under the wrapper.
  if (node->type != JSON_OBJECT || node->key == NULL || node->value == NULL) {
    fprintf(stderr, "Error: json_object_string did not build the string object node under the wrapper.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  // Check the key the node holds.
  if (strcmp(node->key, "key") != 0) {
    fprintf(stderr, "Error: json_object_string did not store the key under the wrapper.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  // Check the value node and the string it holds.
  struct json *value = (struct json *)node->value;
  if (value->type != JSON_STRING || value->value == NULL) {
    fprintf(stderr, "Error: json_object_string did not build the string value node under the wrapper.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  const char *string = (const char *)value->value;
  if (strcmp(string, "value") != 0) {
    fprintf(stderr, "Error: json_object_string did not store the value under the wrapper.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  json_destroy(node);

  // Fail each allocation in turn; json_object_string must return NULL every time.
  for (int call_to_fail = 1; call_to_fail <= allocation_count; ++call_to_fail) {
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(call_to_fail);
    struct json *failed_node = json_object_string("key", "value");
    // Disarm the wrapper before reporting, so nothing else runs failed.
    malloc_wrapper_reset();
    if (failed_node != NULL) {
      fprintf(stderr, "Error: json_object_string returned a node with its %d-th allocation failing.\n", call_to_fail);
      json_destroy(failed_node);
      return EXIT_FAILURE;
    }
  }
  printf("json_object_string returned NULL for each of its %d allocations failing in turn.\n", allocation_count);
  return EXIT_SUCCESS;
}

/**
 * Check that json_object_number returns NULL when one of its allocations fails.
 *
 * The check counts the allocations of one successful call, checks the node
 * it builds, then fails each of those calls in turn and requires NULL back:
 * the builder duplicates its key with st_copy_string, and the wrapper fails
 * st_copy_string calls too, so failing each call in turn runs every failure
 * path of the builder.
 *
 * @return int
 *   EXIT_SUCCESS if every failing allocation returns NULL and the
 *   successful call builds the number object node, otherwise EXIT_FAILURE.
 */
static int check_json_object_number_allocation_failures(void) {
  // Count the allocations of one successful call, no failing call armed.
  malloc_wrapper_reset();
  struct json *node = json_object_number("key", 3.14);
  int allocation_count = malloc_wrapper_call_count();
  if (node == NULL) {
    fprintf(stderr, "Error: json_object_number returned NULL with no failing call.\n");
    return EXIT_FAILURE;
  }
  // Check the successful call still builds the number object node under the wrapper.
  if (node->type != JSON_OBJECT || node->key == NULL || node->value == NULL) {
    fprintf(stderr, "Error: json_object_number did not build the number object node under the wrapper.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  // Check the key the node holds.
  if (strcmp(node->key, "key") != 0) {
    fprintf(stderr, "Error: json_object_number did not store the key under the wrapper.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  // Check the value node and the number it holds.
  struct json *value = (struct json *)node->value;
  if (value->type != JSON_NUMBER || *(double *)value->value != 3.14) {
    fprintf(stderr, "Error: json_object_number did not build the number value node under the wrapper.\n");
    json_destroy(node);
    return EXIT_FAILURE;
  }
  json_destroy(node);

  // Fail each allocation in turn; json_object_number must return NULL every time.
  for (int call_to_fail = 1; call_to_fail <= allocation_count; ++call_to_fail) {
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(call_to_fail);
    struct json *failed_node = json_object_number("key", 3.14);
    // Disarm the wrapper before reporting, so nothing else runs failed.
    malloc_wrapper_reset();
    if (failed_node != NULL) {
      fprintf(stderr, "Error: json_object_number returned a node with its %d-th allocation failing.\n", call_to_fail);
      json_destroy(failed_node);
      return EXIT_FAILURE;
    }
  }
  printf("json_object_number returned NULL for each of its %d allocations failing in turn.\n", allocation_count);
  return EXIT_SUCCESS;
}

/**
 * Builds the number string that the check below fails.
 *
 * @return struct json*
 *   The node; otherwise NULL.
 */
static struct json *build_number_string(void) {
  return json_number_string(3.5);
}

/**
 * Builds the member with a number string that the check below fails.
 *
 * @return struct json*
 *   The node; otherwise NULL.
 */
static struct json *build_object_number_string(void) {
  return json_object_number_string("key", 3.5);
}

/**
 * Check that a builder of a number string returns NULL when one of its
 * allocations fails.
 *
 * The check compares the text of one successful call, then fails each of its
 * allocations in turn and requires NULL back. The memory checks that run the
 * tests find a string that isn't freed.
 *
 * @param struct json *(*build)(void)
 *   The builder.
 * @param const char *beginning
 *   The beginning of the JSON text of what it builds: up to the zeros that
 *   follow the number.
 *
 * @return int
 *   EXIT_SUCCESS if the text is right and every failing allocation returns
 *   NULL, otherwise EXIT_FAILURE.
 */
static int check_number_string_allocation_failures(struct json *(*build)(void), const char *beginning) {
  malloc_wrapper_reset();
  struct json *node = build();
  const int allocation_count = malloc_wrapper_call_count();
  char *text = json_encode(node);
  json_destroy(node);
  int is_right = 0;
  if (text != NULL) {
    const size_t beginning_length = strlen(beginning);
    is_right = (strncmp(text, beginning, beginning_length) == 0);
  }
  free(text);
  for (int call_to_fail = 1; call_to_fail <= allocation_count; ++call_to_fail) {
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(call_to_fail);
    struct json *failed_node = build();
    if (failed_node != NULL) {
      is_right = 0;
    }
    json_destroy(failed_node);
  }
  // Nothing fails any more from here on.
  malloc_wrapper_reset();
  if (is_right == 0) {
    fprintf(stderr, "Error: the builder of %s gave another text, or a node although an allocation failed.\n", beginning);
    return EXIT_FAILURE;
  }
  printf("The builder of %s returned NULL for each of its %d allocations failing in turn.\n", beginning, allocation_count);
  return EXIT_SUCCESS;
}

/** {@inheritdoc} */
int run_json_builder_allocation_unit_tests(void) {
  if (check_json_number_allocation_failures() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_bool_allocation_failures() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_object_allocation_failures() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_object_string_allocation_failures() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_json_object_number_allocation_failures() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_number_string_allocation_failures(build_number_string, "\"3.50") == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (check_number_string_allocation_failures(build_object_number_string, "{\"key\":\"3.50") == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

#endif // JSON_TEST_MALLOC_WRAPPER
