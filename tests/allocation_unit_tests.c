/**
 * @file allocation_unit_tests.c
 * @brief The tests of missing memory: each request of each job fails once.
 */

#include <errno.h>
#include <locale.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <test.h>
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
 * The greatest length of the string before the other values. The first room of a text is
 * smaller, so there is a length for each part of the text that makes just this part ask for
 * more.
 */
#define GREATEST_FIRST_LENGTH 120

/**
 * The reason of a refusal for want of memory.
 */
#define MEMORY_REASON "the memory is missing"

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
   * How often it asks for memory.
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
   * Build the tree, or give NULL when the library refused something.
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
   * How often it asks for memory.
   *
   * @var size_t call_count.
   */
  size_t call_count;
};

/**
 * Tell how a job ended whose work is done.
 *
 * @param int is_right
 *   1 when what the library gave is right; otherwise 0.
 *
 * @return enum allocator_job_result
 *   ALLOCATOR_JOB_DONE or ALLOCATOR_JOB_WRONG.
 */
static enum allocator_job_result find_result(int is_right) {
  return (is_right != 0) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
}

/**
 * Tell how a job ended that was refused.
 *
 * @param int is_memory_missing
 *   1 when the library gave missing memory as its reason; otherwise 0.
 *
 * @return enum allocator_job_result
 *   ALLOCATOR_JOB_FAILED or ALLOCATOR_JOB_WRONG.
 */
static enum allocator_job_result find_refusal(int is_memory_missing) {
  return (is_memory_missing != 0) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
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
  return json_bool(1);
}

/**
 * Create an array with one string. A child that isn't added is freed by the library.
 *
 * @return struct json*
 *   The array, or NULL.
 */
static struct json* build_element(void) {
  struct json *array = json_array();
  struct json *value = json_string("text");
  if (json_array_add(array, value) != 0) {
    json_destroy(array);
    return NULL;
  }
  return array;
}

/**
 * Create an object with one string. A child that isn't added is freed by the library.
 *
 * @return struct json*
 *   The object, or NULL.
 */
static struct json* build_member(void) {
  struct json *object = json_object();
  struct json *value = json_string("text");
  if (json_object_add(object, "key", value) != 0) {
    json_destroy(object);
    return NULL;
  }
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

  enum json_type type = json_type(tree);
  json_destroy(tree);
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
  errno = 0;
  char *text = json_encode(context);
  if (text == NULL) {
    return find_refusal(errno == ENOMEM);
  }

  int is_same = strcmp(text, MIXED_TEXT) == 0;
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
  errno = 0;
  if (json_save(context, SAVED_FILE) != 0) {
    return find_refusal(errno == ENOMEM);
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
  char *text = json_encode(node);
  json_destroy(node);
  struct json *decoded = json_decode(text);
  allocator_free(text);
  if (decoded == NULL) {
    return ALLOCATOR_JOB_FAILED;
  }

  const char *characters = json_node_to_text(decoded);
  int is_same = characters != NULL && strcmp(characters, string) == 0;
  json_destroy(decoded);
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
  struct json_error error = {.line = 1, .column = 1, .reason = ""};
  struct json *tree = json_decode_with_error(context, &error);
  if (tree == NULL) {
    int is_named = strcmp(error.reason, MEMORY_REASON) == 0;
    return find_refusal(is_named != 0 && error.line == 0 && error.column == 0);
  }
  json_destroy(tree);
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
  struct json_error error = {.line = 1, .column = 1, .reason = ""};
  struct json *tree = json_open_with_error(OPENED_FILE, &error);
  if (tree == NULL) {
    // While the file is read, the reason is the system's one.
    const char *system_reason = strerror(ENOMEM);
    int is_named = strcmp(error.reason, MEMORY_REASON) == 0 || strcmp(error.reason, system_reason) == 0;
    return find_refusal(is_named != 0 && error.line == 0);
  }
  json_destroy(tree);
  return ALLOCATOR_JOB_DONE;
}

/**
 * Do a job with enough memory, and count its requests.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return int
 *   0 when it did its work, and asked as often as it should; otherwise 1.
 */
static int check_requests(const struct allocating_job *job) {
  const struct allocator_counter *counter = allocator_counter_of_program();
  size_t earlier_call_count = allocator_counter_calls(counter);
  enum allocator_job_result result = job->run(job->context);
  size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "it asks for memory %zu times (%zu)", job->call_count, call_count);
  return unit_test_report(job->name, result == ALLOCATOR_JOB_DONE && call_count == job->call_count, name);
}

/**
 * Do a job again and again, and let one of its requests fail each time.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return int
 *   0 when it reported each failure, and left no block; otherwise 1.
 */
static int check_each_failure(const struct allocating_job *job) {
  struct allocator_counter *counter = allocator_counter_of_program();
  struct allocator_counter_report report = allocator_counter_fail_each(counter, job->run, job->context, job->call_count + 1);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "each request fails alone (%zu wrong, the first is %zu)", report.wrong_count, report.first_wrong);
  return unit_test_report(job->name, report.wrong_count == 0 && report.failed_count == job->call_count, name);
}

/**
 * Do a job again and again, and let one of its requests and all later ones fail.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return int
 *   0 when it reported each failure, and left no block; otherwise 1.
 */
static int check_no_memory_from(const struct allocating_job *job) {
  struct allocator_counter *counter = allocator_counter_of_program();
  size_t earlier_block_count = allocator_counter_blocks(counter);
  int wrong_count = 0;
  for (size_t request = 1; request <= job->call_count; request++) {
    allocator_counter_fail_from(counter, request);
    enum allocator_job_result result = job->run(job->context);
    allocator_counter_fail_none(counter);
    size_t block_count = allocator_counter_blocks(counter);
    if (result != ALLOCATOR_JOB_FAILED || block_count != earlier_block_count) {
      printf("  Without memory from request %zu on: result %d, and %zu blocks instead of %zu.\n", request, (int)result, block_count, earlier_block_count);
      wrong_count++;
    }
  }
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "each request fails with all after it (%d wrong)", wrong_count);
  return unit_test_report(job->name, wrong_count == 0, name);
}

/**
 * Do a job with enough memory, and with too little in both ways.
 *
 * @param const struct allocating_job *job
 *   The job.
 *
 * @return int
 *   The number of failures.
 */
static int check_job(const struct allocating_job *job) {
  int failure_count = check_requests(job);
  failure_count += check_each_failure(job);
  failure_count += check_no_memory_from(job);
  return failure_count;
}

/**
 * Check the functions that create and add nodes.
 *
 * @return int
 *   The number of failures.
 */
static int check_buildings(void) {
  struct building buildings[] = {
    {"json_string()", build_string, JSON_STRING, 2},
    {"json_number()", build_number, JSON_NUMBER, 1},
    {"json_bool()", build_bool, JSON_BOOLEAN, 1},
    {"json_null()", json_null, JSON_NULL, 1},
    {"json_array()", json_array, JSON_ARRAY, 1},
    {"json_object()", json_object, JSON_OBJECT, 1},
    {"json_array_add()", build_element, JSON_ARRAY, 3},
    {"json_object_add()", build_member, JSON_OBJECT, 4},
  };
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(buildings) / sizeof(buildings[0]); i++) {
    const struct allocating_job job = {buildings[i].name, run_building, &buildings[i], buildings[i].call_count};
    failure_count += check_job(&job);
  }
  return failure_count;
}

/**
 * Check the functions that read and write texts and files.
 *
 * @return int
 *   The number of failures.
 */
static int check_texts_and_files(void) {
  char mixed_text[] = MIXED_TEXT;
  struct json *tree = json_decode(mixed_text);
  int failure_count = unit_test_write_file(OPENED_FILE, mixed_text, sizeof(mixed_text) - 1);
  const struct allocating_job jobs[] = {
    {"json_encode()", encode_tree, tree, 2},
    {"json_save()", save_tree, tree, 5},
    {"json_encode() and json_decode() of a long string", keep_long_string, NULL, 12},
    {"json_decode_with_error()", decode_text, mixed_text, 15},
    {"json_open_with_error()", open_file, NULL, 16},
  };
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failure_count += check_job(&jobs[i]);
  }
  json_destroy(tree);
  failure_count += remove(OPENED_FILE) != 0;
  failure_count += remove(SAVED_FILE) != 0;
  return failure_count;
}

/**
 * Check a number in a language with a decimal comma, for which its text is copied.
 *
 * @return int
 *   The number of failures; 0 when the machine doesn't have the language.
 */
static int check_comma_language(void) {
  if (setlocale(LC_ALL, "es_ES.utf8") == NULL) {
    printf("[Skipped] This machine doesn't have the language es_ES.utf8.\n");
    return 0;
  }

  char number_text[] = "1.5";
  const struct allocating_job job = {"json_decode_with_error() of 1.5 in Spanish", decode_text, number_text, 3};
  int failure_count = check_job(&job);
  (void)setlocale(LC_ALL, "C"); // It never fails for "C".
  return failure_count;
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
  int failure_count = json_array_add(array, first);
  struct json *second = json_decode(MIXED_TEXT);
  failure_count += json_array_add(array, second);

  struct allocator_counter *counter = allocator_counter_of_program();
  allocator_counter_fail_once(counter, 3); // The first two are the buffer and its room.
  errno = 0;
  char *text = json_encode(array);
  int reason = errno;
  allocator_counter_fail_none(counter);
  int is_written = text != NULL;
  allocator_free(text);
  json_destroy(array);
  if (is_written != 0) {
    return find_result(failure_count == 0);
  }
  return find_refusal(failure_count == 0 && reason == ENOMEM);
}

/**
 * Check that each part of a text says when it finds no memory to grow.
 *
 * @return int
 *   0 when none ends in a wrong way, and more than half of the texts are refused; otherwise 1.
 */
static int check_growth(void) {
  int refused_count = 0;
  int wrong_count = 0;
  for (size_t length = 0; length <= GREATEST_FIRST_LENGTH; length++) {
    enum allocator_job_result result = encode_without_growth(length);
    refused_count += result == ALLOCATOR_JOB_FAILED;
    wrong_count += result == ALLOCATOR_JOB_WRONG;
  }
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "without memory to grow, %d texts are refused, and %d end in a wrong way", refused_count, wrong_count);
  return unit_test_report("json_encode()", wrong_count == 0 && refused_count > GREATEST_FIRST_LENGTH / 2, name);
}

/** {@inheritdoc} */
int run_allocation_unit_tests(void) {
  int failure_count = check_buildings();
  failure_count += check_texts_and_files();
  failure_count += check_comma_language();
  failure_count += check_growth();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
