/*
  +----------------------------------------------------------------------+
  | Copyright 2024-2026 Adrián Morelos                                   |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file allocation_unit_tests.c
 * @brief The tests of missing memory: each request of each job fails once.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <allocator_counter_failures.h>
#include <test.h>
#include <test_files.h>
#include <test_surroundings.h>
#include "allocation_unit_tests.h"
#include "tree_checks.h"

/**
 * The file that a job writes, and the one that another job reads.
 */
#define SAVED_FILE "saved.json"
#define OPENED_FILE "opened.json"

/**
 * A text with a value of every kind, and with escapes in a key and in a string.
 */
#define MIXED_TEXT "{\"a\\n\":\"b\\\"c\\u0001\",\"d\":[1,true,null,{},[],{\"e\":false}]}"

/**
 * The length of a string of control characters, whose escapes make its text grow often.
 */
#define LONG_STRING_LENGTH 1000

/**
 * The length of a number that libstr needs memory for. A shorter one needs none.
 */
#define LONG_NUMBER_LENGTH 5000

/**
 * The greatest length of the string before the other values. The first room of a text is
 * smaller, so there is a length for each part of the text that makes just this part ask for
 * more.
 */
#define GREATEST_FIRST_LENGTH 120

/**
 * More requests than any job here makes, for the ones whose number isn't known.
 */
#define MOST_ROUNDS 100

/**
 * The reason of a refusal for want of memory.
 */
#define MEMORY_REASON "there is not enough memory"

/**
 * One job that asks for memory.
 */
struct allocating_job {

  /**
   * What it does, for the report.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Do the job, and free everything. ALLOCATOR_JOB_FAILED says that memory was missing, and
   * that the library reported it as its header says.
   *
   * @var allocator_job_function run.
   */
  allocator_job_function run;

  /**
   * What it gets: its struct building, its tree, or NULL.
   *
   * @var void *context.
   */
  void *context;

  /**
   * How often it asks for memory. 0 when libstr or libfile ask for it too: how often they do can
   * change with their next version. Then each request fails all the same.
   *
   * @var size_t call_count.
   */
  size_t call_count;
};

/**
 * A function that builds a small tree.
 */
struct building {

  /**
   * What it calls, for the report.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Build the tree. It is NULL, or a child is missing, when the library found no memory.
   *
   * @var struct json* (*build)(void).
   */
  struct json* (*build)(void);

  /**
   * The type of the tree.
   *
   * @var enum json_type type.
   */
  enum json_type type;

  /**
   * The number of its children.
   *
   * @var size_t child_count.
   */
  size_t child_count;

  /**
   * How often it asks for memory.
   *
   * @var size_t call_count.
   */
  size_t call_count;
};

/**
 * Tell how a job ended whose work is done.
 *
 * @param bool is_right
 *   True when what the library gave is right.
 *
 * @return enum allocator_job_result
 *   ALLOCATOR_JOB_DONE or ALLOCATOR_JOB_WRONG.
 */
static enum allocator_job_result find_result(bool is_right) {
  return is_right ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
}

/**
 * Tell how a job ended that was refused.
 *
 * @param bool is_memory_missing
 *   True when the library gave missing memory as its reason.
 *
 * @return enum allocator_job_result
 *   ALLOCATOR_JOB_FAILED or ALLOCATOR_JOB_WRONG.
 */
static enum allocator_job_result find_refusal(bool is_memory_missing) {
  return is_memory_missing ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
}

/**
 * Tell whether an error says that there is not enough memory, and nothing else.
 *
 * @param const struct json_error *error
 *   The error.
 *
 * @return bool
 *   True when its status and its reason say so, and it has no place.
 */
static bool is_about_memory(const struct json_error *error) {
  bool has_reason = (strcmp(error->reason, MEMORY_REASON) == 0);
  return has_reason && error->status == JSON_NO_MEMORY && error->line + error->column == 0;
}

/**
 * Create a string.
 *
 * @return struct json*
 *   The node, or NULL.
 */
static struct json* build_string(void) {
  return json_string("text");
}

/**
 * Create a number.
 *
 * @return struct json*
 *   The node, or NULL.
 */
static struct json* build_number(void) {
  return json_number(1.5);
}

/**
 * Create a truth value.
 *
 * @return struct json*
 *   The node, or NULL.
 */
static struct json* build_bool(void) {
  return json_bool(true);
}

/**
 * Create a node with three numbers.
 *
 * @return struct json*
 *   The node, or NULL.
 */
static struct json* build_numbers(void) {
  const double numbers[] = {1.5, 2.5, 3.5};
  return json_numbers(numbers, sizeof(numbers) / sizeof(numbers[0]));
}

/**
 * Create an array with one string. Without memory for the child, the array remembers it.
 *
 * @return struct json*
 *   The array, or NULL.
 */
static struct json* build_element(void) {
  struct json *array = json_array();
  struct json *value = json_string("text");
  json_array_add(array, value);
  return array;
}

/**
 * Create an object with one string. Without memory for the child or for its name, the object
 * remembers it.
 *
 * @return struct json*
 *   The object, or NULL.
 */
static struct json* build_member(void) {
  struct json *object = json_object();
  struct json *value = json_string("text");
  json_object_add(object, "key", value);
  return object;
}

/**
 * Create an object with a member of each call that adds one. Without memory for one of them, the
 * object remembers it.
 *
 * @return struct json*
 *   The object, or NULL.
 */
static struct json* build_members(void) {
  struct json *object = json_object();
  json_add_double(object, "double", 1.5);
  json_add_int(object, "int", 1);
  json_add_size(object, "size", 2);
  json_add_text(object, "text", "text");
  json_add_bool(object, "bool", true);
  (void)json_add_array(object, "array"); // The object has it, and the count of its members shows it.
  (void)json_add_object(object, "object");
  const double numbers[] = {1.5, 2.5};
  json_add_numbers(object, "numbers", numbers, 2);
  const size_t sizes[] = {3, 4};
  json_add_sizes(object, "sizes", sizes, 2);
  return object;
}

/**
 * Build a small tree, and free it.
 *
 * @param void *context
 *   Its struct building.
 *
 * @return enum allocator_job_result
 *   How it ended.
 */
static enum allocator_job_result run_building(void *context) {
  const struct building *building = context;
  struct json *tree = building->build();
  if (tree == NULL) {
    return ALLOCATOR_JOB_FAILED;
  }

  size_t child_count = json_count(tree);
  if (child_count < building->child_count) {
    // The container remembers why it has no child.
    struct json_error error = {.line = 1, .column = 1};
    const char *text = json_encode(tree, &error);
    json_destroy(&tree);
    bool is_memory_missing = is_about_memory(&error);
    return find_refusal(text == NULL && is_memory_missing);
  }
  enum json_type type = json_type(tree);
  json_destroy(&tree);
  return find_result(type == building->type);
}

/**
 * Write the text of a tree.
 *
 * @param void *context
 *   The tree of MIXED_TEXT.
 *
 * @return enum allocator_job_result
 *   How it ended.
 */
static enum allocator_job_result encode_tree(void *context) {
  struct json_error error = {.line = 1, .column = 1};
  char *text = json_encode(context, &error);
  if (text == NULL) {
    bool is_memory_missing = is_about_memory(&error);
    return find_refusal(is_memory_missing);
  }

  bool is_same = (strcmp(text, MIXED_TEXT) == 0);
  allocator_free(text);
  return find_result(is_same);
}

/**
 * Save a tree.
 *
 * @param void *context
 *   The tree of MIXED_TEXT.
 *
 * @return enum allocator_job_result
 *   How it ended.
 */
static enum allocator_job_result save_tree(void *context) {
  struct json_error error = {.line = 1, .column = 1};
  enum json_status status = json_save(context, SAVED_FILE, &error);
  if (status != JSON_OK) {
    bool is_memory_missing = status == JSON_NO_MEMORY && is_about_memory(&error) && error.system_error == 0;
    return find_refusal(is_memory_missing);
  }
  return ALLOCATOR_JOB_DONE;
}

/**
 * Write a long string whose text grows often, and read it again.
 *
 * @param void *context
 *   Nothing.
 *
 * @return enum allocator_job_result
 *   How it ended.
 */
static enum allocator_job_result keep_long_string(void *context) {
  (void)context; // An allocator_job_function has this argument.
  char string[LONG_STRING_LENGTH + 1];
  memset(string, '\1', LONG_STRING_LENGTH);
  string[LONG_STRING_LENGTH] = '\0';
  struct json *node = json_string(string);
  char *text = json_encode(node, NULL);
  json_destroy(&node);
  struct json *decoded = json_decode(text, NULL);
  allocator_free(text);
  if (decoded == NULL) {
    return ALLOCATOR_JOB_FAILED;
  }

  const char *characters = json_node_to_text(decoded);
  bool is_same = characters != NULL && strcmp(characters, string) == 0;
  json_destroy(&decoded);
  return find_result(is_same);
}

/**
 * Read a text, and look at the reason when it is refused.
 *
 * @param void *context
 *   The text, which is right.
 *
 * @return enum allocator_job_result
 *   How it ended.
 */
static enum allocator_job_result decode_text(void *context) {
  struct json_error error = {.line = 1, .column = 1};
  struct json *tree = json_decode(context, &error);
  if (tree == NULL) {
    bool is_memory_missing = is_about_memory(&error);
    return find_refusal(is_memory_missing);
  }
  json_destroy(&tree);
  return ALLOCATOR_JOB_DONE;
}

/**
 * Open a file, and look at the reason when it is refused.
 *
 * @param void *context
 *   Nothing.
 *
 * @return enum allocator_job_result
 *   How it ended.
 */
static enum allocator_job_result open_file(void *context) {
  (void)context;
  struct json_error error = {.line = 1, .column = 1};
  struct json *tree = json_open(OPENED_FILE, JSON_NO_LIMIT, &error);
  if (tree == NULL) {
    bool is_memory_missing = is_about_memory(&error) && error.system_error == 0;
    return find_refusal(is_memory_missing);
  }
  json_destroy(&tree);
  return ALLOCATOR_JOB_DONE;
}

/**
 * Do a job with too little memory in both ways.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_job(const struct allocating_job *job) {
  struct allocator_counter *counter = allocator_counter_of_program();
  const struct allocator_counter_job counted_job = {.run = job->run, .context = job->context, .request_count = job->call_count, .most_rounds = MOST_ROUNDS};
  struct allocator_counter_result result = allocator_counter_fail_both_ways(counter, &counted_job);
  return unit_test_report(job->name, result.text, result.is_right);
}

/**
 * Check the functions that create and add nodes.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_buildings(void) {
  struct building buildings[] = {
    {"json_string()", build_string, JSON_STRING, 0, 2},
    {"json_number()", build_number, JSON_NUMBER, 0, 1},
    {"json_bool()", build_bool, JSON_BOOLEAN, 0, 1},
    {"json_null()", json_null, JSON_NULL, 0, 1},
    {"json_numbers()", build_numbers, JSON_NUMBERS, 3, 2},
    {"json_array()", json_array, JSON_ARRAY, 0, 1},
    {"json_object()", json_object, JSON_OBJECT, 0, 1},
    {"json_array_add()", build_element, JSON_ARRAY, 1, 3},
    {"json_object_add()", build_member, JSON_OBJECT, 1, 4},
    {"the calls that add a member", build_members, JSON_OBJECT, 9, 22},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(buildings) / sizeof(buildings[0]); i++) {
    const struct allocating_job job = {buildings[i].name, run_building, &buildings[i], buildings[i].call_count};
    failure_count += check_job(&job);
  }
  return failure_count;
}

/**
 * Check the functions that read and write texts and files.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_texts_and_files(void) {
  char mixed_text[] = MIXED_TEXT;
  struct json *tree = json_decode(mixed_text, NULL);
  size_t failure_count = unit_test_write_text(OPENED_FILE, mixed_text);
  const struct allocating_job jobs[] = {
    {"json_encode()", encode_tree, tree, 0},
    {"json_save()", save_tree, tree, 0},
    {"json_encode() and json_decode() of a long string", keep_long_string, NULL, 0},
    {"json_decode()", decode_text, mixed_text, 0},
    {"json_open()", open_file, NULL, 0},
  };
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failure_count += check_job(&jobs[i]);
  }
  json_destroy(&tree);
  failure_count += (remove(OPENED_FILE) != 0);
  failure_count += (remove(SAVED_FILE) != 0);
  return failure_count;
}

/**
 * Check one job.
 *
 * @param void *context
 *   The job, a struct allocating_job *.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_one_job(void *context) {
  const struct allocating_job *job = context;
  return check_job(job);
}

/**
 * Check a number in a language with a decimal comma.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_comma_language(void) {
  char number_text[] = "1.5";
  struct allocating_job job = {"json_decode() of 1.5 in Spanish", decode_text, number_text, 0};
  return unit_test_in_language("es_ES.utf8", "0,5", check_one_job, &job);
}

/**
 * Check a number with very many digits, whose text is copied before it is read.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_long_number(void) {
  char number_text[LONG_NUMBER_LENGTH + 1];
  memset(number_text, '1', LONG_NUMBER_LENGTH);
  number_text[1] = '.';
  number_text[LONG_NUMBER_LENGTH] = '\0';
  struct allocating_job job = {"json_decode() of a number with 5,000 characters", decode_text, number_text, 0};
  return check_job(&job);
}

/**
 * Write a string and the values of MIXED_TEXT, and let the text find no memory to grow.
 *
 * @param size_t length
 *   The length of the string.
 *
 * @return enum allocator_job_result
 *   How it ended. ALLOCATOR_JOB_DONE when the text had room enough, or didn't grow.
 */
static enum allocator_job_result encode_without_growth(size_t length) {
  char string[GREATEST_FIRST_LENGTH + 1];
  memset(string, 'a', length);
  string[length] = '\0';
  struct json *array = json_array();
  struct json *first = json_string(string);
  json_array_add(array, first);
  struct json *second = json_decode(MIXED_TEXT, NULL);
  json_array_add(array, second);
  bool is_complete = (json_count(array) == 2);

  struct allocator_counter *counter = allocator_counter_of_program();
  allocator_counter_fail_once(counter, 3); // The first two are the buffer and its room.
  struct json_error error = {.line = 1, .column = 1};
  char *text = json_encode(array, &error);
  allocator_counter_fail_none(counter);
  json_destroy(&array);
  if (text != NULL) {
    allocator_free(text);
    return find_result(is_complete && error.status == JSON_OK);
  }
  bool is_memory_missing = is_about_memory(&error);
  return find_refusal(is_complete && is_memory_missing);
}

/**
 * Check that each part of a text says when it finds no memory to grow.
 *
 * @return size_t
 *   0 when none ends in a wrong way, and more than half of the texts are refused; otherwise 1.
 */
static size_t check_growth(void) {
  int refused_count = 0;
  int wrong_count = 0;
  for (size_t length = 0; length <= GREATEST_FIRST_LENGTH; length++) {
    enum allocator_job_result result = encode_without_growth(length);
    refused_count += (result == ALLOCATOR_JOB_FAILED);
    wrong_count += (result == ALLOCATOR_JOB_WRONG);
  }
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "without memory to grow, %d texts are refused, and %d end in a wrong way", refused_count, wrong_count);
  return unit_test_report("json_encode()", name, wrong_count == 0 && refused_count > GREATEST_FIRST_LENGTH / 2);
}

/** {@inheritdoc} */
size_t run_allocation_unit_tests(void) {
  size_t failure_count = check_buildings();
  failure_count += check_texts_and_files();
  failure_count += check_comma_language();
  failure_count += check_long_number();
  failure_count += check_growth();
  return failure_count;
}
