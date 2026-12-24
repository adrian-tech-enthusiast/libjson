#include <errno.h>
#include <locale.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/json.h"
#include "allocation_unit_tests.h"

/**
 * Room for the name of a check: its text, and a JSON text or two.
 */
#define NAME_SIZE 512

/**
 * The file that json_save() writes and json_open() reads.
 */
#define ALLOCATION_FILE "build/allocation_unit_tests.json"

/**
 * A text with a value of every kind, and with escapes in a key and in a string.
 */
#define MIXED_TEXT "{\"a\\n\":\"b\\\"c\\u0001\",\"d\":[1,true,null,{},[],{\"e\":false}]}"

/**
 * The length of a string that json_encode() can't write without more room, and the
 * length of the escape for each of its characters, such as \u0001.
 */
#define LONG_STRING_LENGTH 1000
#define ESCAPE_LENGTH 6

/**
 * The greatest length of the string before the other values. The first block of a
 * text is shorter, so there is a length for each part of the text that makes just
 * this part ask for more room.
 */
#define GREATEST_FIRST_LENGTH 120

/**
 * How a job can end.
 */
enum job_result {
  JOB_DONE,
  JOB_REFUSED,
  JOB_WRONG
};

/**
 * One job that builds a tree.
 */
struct building_job {
  /**
   * What the job is, for the pass or fail line.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Builds the tree. NULL says that memory was missing, and then nothing is left.
   *
   * @var struct json *(*build)(void).
   */
  struct json *(*build)(void);

  /**
   * The text of the tree.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * How often the job asks for memory.
   *
   * @var size_t call_count.
   */
  size_t call_count;
};

/**
 * One job that uses a tree.
 */
struct using_job {
  /**
   * What the job is, for the pass or fail line.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Does the job with the tree of MIXED_TEXT, and frees what it got. JOB_REFUSED
   * says that memory was missing and that the library reported it as its header
   * says.
   *
   * @var enum job_result (*run)(struct json *tree).
   */
  enum job_result (*run)(struct json *tree);

  /**
   * How often the job asks for memory.
   *
   * @var size_t call_count.
   */
  size_t call_count;
};

/**
 * Creates a string.
 *
 * @return struct json*
 *   The node, or NULL.
 */
static struct json *build_string(void) {
  return json_string("text");
}

/**
 * Creates a number.
 *
 * @return struct json*
 *   The node, or NULL.
 */
static struct json *build_number(void) {
  return json_number(1.5);
}

/**
 * Creates true.
 *
 * @return struct json*
 *   The node, or NULL.
 */
static struct json *build_bool(void) {
  return json_bool(1);
}

/**
 * Creates a member with a value that is made before it.
 *
 * @return struct json*
 *   The node, or NULL.
 */
static struct json *build_member(void) {
  struct json *value = json_null();
  if (value == NULL) {
    return NULL;
  }
  struct json *member = json_object("key", value);
  if (member == NULL) {
    json_destroy(value);
  }
  return member;
}

/**
 * Creates a member with a string.
 *
 * @return struct json*
 *   The node, or NULL.
 */
static struct json *build_member_string(void) {
  return json_object_string("key", "text");
}

/**
 * Creates a member with a number.
 *
 * @return struct json*
 *   The node, or NULL.
 */
static struct json *build_member_number(void) {
  return json_object_number("key", 1.5);
}

/**
 * Creates a string that holds a number.
 *
 * @return struct json*
 *   The node, or NULL.
 */
static struct json *build_number_string(void) {
  return json_number_string(1.5);
}

/**
 * Creates a member with a string that holds a number.
 *
 * @return struct json*
 *   The node, or NULL.
 */
static struct json *build_member_number_string(void) {
  return json_object_number_string("key", 1.5);
}

/**
 * Decodes the text with a value of every kind.
 *
 * @return struct json*
 *   The tree, or NULL.
 */
static struct json *build_decoded(void) {
  return json_decode(MIXED_TEXT);
}

/**
 * Pushes two members and a value into an array with one call.
 *
 * @return struct json*
 *   The array, or NULL.
 */
static struct json *build_pushed_array(void) {
  struct json *array = json_array();
  struct json *items[] = {json_object_number("x", 1), json_bool(0), json_object_number("y", 2)};
  if (json_push_multiple(array, items, 3) != 0) {
    // All items still belong to this function.
    json_destroy_multiple(items, 3);
    json_destroy(array);
    return NULL;
  }
  return array;
}

/**
 * Encodes the tree.
 *
 * @param struct json *tree
 *   The tree.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result encode_tree(struct json *tree) {
  errno = 0;
  char *text = json_encode(tree);
  if (text == NULL) {
    return (errno == ENOMEM) ? JOB_REFUSED : JOB_WRONG;
  }
  const int difference = strcmp(text, MIXED_TEXT);
  allocator_free(text);
  return (difference == 0) ? JOB_DONE : JOB_WRONG;
}

/**
 * Saves the tree.
 *
 * @param struct json *tree
 *   The tree.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result save_tree(struct json *tree) {
  errno = 0;
  if (json_save(tree, ALLOCATION_FILE) != 0) {
    return (errno == ENOMEM) ? JOB_REFUSED : JOB_WRONG;
  }
  return JOB_DONE;
}

/**
 * Encodes a long string of control characters. The library makes room for the
 * string at once, and its escapes need more, so the text grows between them too.
 *
 * @param struct json *tree
 *   Any tree. It is left alone.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result encode_long_string(struct json *tree) {
  (void)tree;
  char string[LONG_STRING_LENGTH + 1];
  memset(string, '\1', LONG_STRING_LENGTH);
  string[LONG_STRING_LENGTH] = '\0';
  struct json *node = json_string(string);
  if (node == NULL) {
    return JOB_REFUSED;
  }
  errno = 0;
  char *text = json_encode(node);
  const int reason = errno;
  json_destroy(node);
  if (text == NULL) {
    return (reason == ENOMEM) ? JOB_REFUSED : JOB_WRONG;
  }
  struct json *decoded = json_decode(text);
  const size_t length = strlen(text);
  allocator_free(text);
  if (decoded == NULL) {
    return JOB_REFUSED;
  }
  // The escapes stand between two quotes, and give the same string again.
  const int difference = strcmp(decoded->value, string);
  json_destroy(decoded);
  return (difference == 0 && length == LONG_STRING_LENGTH * ESCAPE_LENGTH + 2) ? JOB_DONE : JOB_WRONG;
}

/**
 * Searches for an index in a node that is no array, which needs a text of the
 * index.
 *
 * @param struct json *tree
 *   Any tree. It is left alone.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result find_index_in_object(struct json *tree) {
  (void)tree;
  struct json *member = json_object_number("0", 7);
  if (member == NULL) {
    return JOB_REFUSED;
  }
  const struct json *found = json_find_node_by_index(member, 0);
  const int is_found = (found != NULL);
  json_destroy(member);
  return (is_found == 1) ? JOB_DONE : JOB_REFUSED;
}

/**
 * Decodes the text, and compares the reason of a failure.
 *
 * @param struct json *tree
 *   Any tree. It is left alone.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result decode_with_reason(struct json *tree) {
  (void)tree;
  struct json_error error = {.line = 1, .column = 1, .reason = ""};
  struct json *decoded = json_decode_with_error(MIXED_TEXT, &error);
  if (decoded == NULL) {
    const int difference = strcmp(error.reason, "the memory is missing");
    return (difference == 0 && error.line == 0 && error.column == 0) ? JOB_REFUSED : JOB_WRONG;
  }
  json_destroy(decoded);
  return JOB_DONE;
}

/**
 * Decodes a number with a point, and compares the reason of a failure.
 *
 * @param struct json *tree
 *   Any tree. It is left alone.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result decode_number_with_reason(struct json *tree) {
  (void)tree;
  struct json_error error = {.line = 1, .column = 1, .reason = ""};
  struct json *decoded = json_decode_with_error("1.5", &error);
  if (decoded == NULL) {
    const int difference = strcmp(error.reason, "the memory is missing");
    return (difference == 0 && error.line == 0) ? JOB_REFUSED : JOB_WRONG;
  }
  double number = 0.0;
  const int status = json_node_to_double(decoded, &number);
  json_destroy(decoded);
  return (status == 0 && number == 1.5) ? JOB_DONE : JOB_WRONG;
}

/**
 * Opens the file that save_tree() wrote, and compares the reason of a failure.
 *
 * @param struct json *tree
 *   Any tree. It is left alone.
 *
 * @return enum job_result
 *   How the job ended.
 */
static enum job_result open_with_reason(struct json *tree) {
  (void)tree;
  struct json_error error = {.line = 1, .column = 1, .reason = ""};
  struct json *decoded = json_open_with_error(ALLOCATION_FILE, &error);
  if (decoded == NULL) {
    // The memory for the file's text is missing in libfile, which gives the
    // reason of the system.
    const char *system_reason = strerror(ENOMEM);
    const int difference = strcmp(error.reason, "the memory is missing");
    const int system_difference = strcmp(error.reason, system_reason);
    return (error.line == 0 && (difference == 0 || system_difference == 0)) ? JOB_REFUSED : JOB_WRONG;
  }
  json_destroy(decoded);
  return JOB_DONE;
}

/**
 * Reports how often a job asked for memory while there was enough.
 *
 * @param const char *name
 *   The job.
 * @param int is_done
 *   1 when it gave its result, otherwise 0.
 * @param size_t call_count
 *   How often it asked for memory.
 * @param size_t expected_call_count
 *   How often it has to ask.
 *
 * @return int
 *   The number of failed checks.
 */
static int report_job(const char *name, int is_done, size_t call_count, size_t expected_call_count) {
  char check_name[NAME_SIZE];
  snprintf(check_name, sizeof(check_name), "it asks for memory %zu times (%zu), and gives its result", expected_call_count, call_count);
  return unit_test_report(name, is_done == 1 && call_count == expected_call_count, check_name);
}

/**
 * Builds one tree with enough memory, and then with each of its allocations
 * failing: first only that one, and then all from that one on.
 *
 * @param const struct building_job *job
 *   The job.
 * @param struct allocator_counter *counter
 *   The counter behind the allocator. It has no block now.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_building(const struct building_job *job, struct allocator_counter *counter) {
  const size_t earlier_call_count = allocator_counter_calls(counter);
  struct json *tree = job->build();
  const size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  char *text = json_encode(tree);
  const int is_right = (text != NULL && strcmp(text, job->text) == 0);
  if (is_right == 0) {
    printf("  The tree is %s, expected %s.\n", (text == NULL) ? "refused" : text, job->text);
  }
  allocator_free(text);
  json_destroy(tree);
  int failures = report_job(job->name, is_right, call_count, job->call_count);
  for (size_t i = 1; i <= call_count; i++) {
    allocator_counter_fail_once(counter, i);
    struct json *tree_of_one = job->build();
    allocator_counter_fail_from(counter, i);
    struct json *tree_of_all = job->build();
    allocator_counter_fail_none(counter);
    const size_t block_count = allocator_counter_blocks(counter);
    const int is_reported = (tree_of_one == NULL && tree_of_all == NULL && block_count == 0);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "it reports that request %zu fails (%zu blocks left)", i, block_count);
    failures += unit_test_report(job->name, is_reported, name);
    json_destroy(tree_of_one);
    json_destroy(tree_of_all);
  }
  return failures;
}

/**
 * Uses one tree with enough memory, and then with each allocation failing: first
 * only that one, and then all from that one on.
 *
 * @param const struct using_job *job
 *   The job.
 * @param struct json *tree
 *   The tree.
 * @param struct allocator_counter *counter
 *   The counter behind the allocator. It has the blocks of the tree now.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_using(const struct using_job *job, struct json *tree, struct allocator_counter *counter) {
  const size_t tree_block_count = allocator_counter_blocks(counter);
  const size_t earlier_call_count = allocator_counter_calls(counter);
  const enum job_result result = job->run(tree);
  const size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  int failures = report_job(job->name, result == JOB_DONE, call_count, job->call_count);
  for (size_t i = 1; i <= call_count; i++) {
    allocator_counter_fail_once(counter, i);
    const enum job_result result_of_one = job->run(tree);
    allocator_counter_fail_from(counter, i);
    const enum job_result result_of_all = job->run(tree);
    allocator_counter_fail_none(counter);
    const size_t block_count = allocator_counter_blocks(counter);
    const int is_reported = (result_of_one == JOB_REFUSED && result_of_all == JOB_REFUSED && block_count == tree_block_count);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "it reports that request %zu fails (%d and %d, %zu blocks instead of %zu)", i, (int)result_of_one, (int)result_of_all, block_count, tree_block_count);
    failures += unit_test_report(job->name, is_reported, name);
  }
  return failures;
}

/**
 * Runs all jobs that build a tree.
 *
 * @param struct allocator_counter *counter
 *   The counter behind the allocator. It has no block now.
 *
 * @return int
 *   The number of failures.
 */
static int check_buildings(struct allocator_counter *counter) {
  const struct building_job jobs[] = {
    {"json_string()", build_string, "\"text\"", 2},
    {"json_number()", build_number, "1.5", 2},
    {"json_bool()", build_bool, "true", 2},
    {"json_null()", json_null, "null", 1},
    {"json_array()", json_array, "[]", 1},
    {"json_empty_object()", json_empty_object, "{}", 1},
    {"json_object()", build_member, "{\"key\":null}", 3},
    {"json_object_string()", build_member_string, "{\"key\":\"text\"}", 4},
    {"json_object_number()", build_member_number, "{\"key\":1.5}", 4},
    {"json_number_string()", build_number_string, "\"1.5000000000000\"", 2},
    {"json_object_number_string()", build_member_number_string, "{\"key\":\"1.5000000000000\"}", 5},
    {"json_decode()", build_decoded, MIXED_TEXT, 22},
    {"json_push_multiple() with members into an array", build_pushed_array, "[{\"x\":1},false,{\"y\":2}]", 13}
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failures += check_building(&jobs[i], counter);
  }
  return failures;
}

/**
 * Decodes a number in a language with a comma, where libstr needs memory to read
 * the point.
 *
 * @param struct allocator_counter *counter
 *   The counter behind the allocator. It has no block now.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_comma_language(struct allocator_counter *counter) {
  if (setlocale(LC_ALL, "es_ES.utf8") == NULL) {
    printf("[Skipped] This machine doesn't have the language es_ES.utf8.\n");
    return 0;
  }
  const struct using_job job = {"json_decode_with_error() of 1.5 in Spanish", decode_number_with_reason, 6};
  const int failures = check_using(&job, NULL, counter);
  // Every program starts in this language, and the tests after this one need it.
  (void)setlocale(LC_ALL, "C");
  return failures;
}

/**
 * Runs all jobs that use a tree.
 *
 * @param struct allocator_counter *counter
 *   The counter behind the allocator. It has no block now.
 *
 * @return int
 *   The number of failures.
 */
static int check_usings(struct allocator_counter *counter) {
  // The file of json_save() is the one that json_open_with_error() reads.
  const struct using_job jobs[] = {
    {"json_encode()", encode_tree, 2},
    {"json_encode() of a long string", encode_long_string, 14},
    {"json_save()", save_tree, 2},
    {"json_decode_with_error()", decode_with_reason, 22},
    {"json_open_with_error()", open_with_reason, 23},
    {"json_find_node_by_index() in an object", find_index_in_object, 5}
  };
  struct json *tree = json_decode(MIXED_TEXT);
  if (tree == NULL) {
    return unit_test_report("json_decode()", 0, "the text of the jobs is read");
  }
  int failures = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    // A failed json_save() leaves no file, so this one is written again.
    (void)json_save(tree, ALLOCATION_FILE);
    failures += check_using(&jobs[i], tree, counter);
  }
  json_destroy(tree);
  (void)remove(ALLOCATION_FILE);
  return failures;
}

/**
 * Creates an array of a string and the tree of MIXED_TEXT.
 *
 * @param size_t length
 *   The length of the string, at most GREATEST_FIRST_LENGTH.
 *
 * @return struct json*
 *   The array.
 */
static struct json *build_shifted_tree(size_t length) {
  char string[GREATEST_FIRST_LENGTH + 1];
  memset(string, 'a', length);
  string[length] = '\0';
  struct json *items[] = {json_string(string), json_decode(MIXED_TEXT)};
  struct json *array = json_array();
  (void)json_push_multiple(array, items, 2);
  return array;
}

/**
 * Lets the text grow at each of its parts, without memory for that.
 *
 * @param struct allocator_counter *counter
 *   The counter behind the allocator. It has no block now.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_growth(struct allocator_counter *counter) {
  size_t refused_count = 0;
  size_t wrong_count = 0;
  for (size_t length = 0; length <= GREATEST_FIRST_LENGTH; length++) {
    struct json *tree = build_shifted_tree(length);
    const size_t block_count = allocator_counter_blocks(counter);
    // json_encode() makes two blocks before it writes anything.
    allocator_counter_fail_once(counter, 3);
    errno = 0;
    char *text = json_encode(tree);
    const int reason = errno;
    allocator_counter_fail_none(counter);
    if (text == NULL) {
      refused_count++;
      const size_t left_count = allocator_counter_blocks(counter);
      wrong_count += (reason != ENOMEM || left_count != block_count);
    }
    allocator_free(text);
    json_destroy(tree);
  }
  // Only the shortest texts fit into the first block.
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "without memory to grow, more than half of the texts are refused (%zu), and none in a wrong way (%zu)", refused_count, wrong_count);
  return unit_test_report("json_encode()", wrong_count == 0 && refused_count > GREATEST_FIRST_LENGTH / 2, name);
}

/** {@inheritdoc} */
int run_allocation_unit_tests(struct allocator_counter *counter) {
  int failures = check_buildings(counter);
  failures += check_comma_language(counter);
  failures += check_usings(counter);
  failures += check_growth(counter);
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
