#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <filehelper.h>
#include <test.h>
#include "../include/json.h"
#include "json_error_unit_tests.h"
#include "tree_checks.h"

/**
 * The files that the checks write, and one that is never there.
 */
#define ERROR_FILE "build/json_error_unit_tests.json"
#define MISSING_FILE "build/json_error_unit_tests_missing.json"
#define MISSING_FOLDER_FILE "build/json_error_unit_tests_missing/file.json"

/**
 * Room for the longest file that the checks write byte by byte.
 */
#define LARGEST_FILE 16

/**
 * A text that is refused, beside one that differs in the mistake only.
 */
struct refused_text {
  /**
   * The text that is refused.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The text without the mistake.
   *
   * @var const char *right_text.
   */
  const char *right_text;

  /**
   * What json_error_text() has to give.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * The contents of a file with a zero byte in it.
 */
struct file_with_zero_byte {
  /**
   * The bytes of the file.
   *
   * @var const char *bytes.
   */
  const char *bytes;

  /**
   * Their number.
   *
   * @var size_t length.
   */
  size_t length;

  /**
   * What json_error_text() has to give.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Checks that an error gives the expected text.
 *
 * @param const struct json_error *error
 *   The error.
 * @param const char *expected
 *   The text.
 *
 * @return int
 *   1 when both are the same, otherwise 0.
 */
static int gives_text(const struct json_error *error, const char *expected) {
  char text[JSON_ERROR_TEXT_SIZE] = "";
  const int status = json_error_text(error, text, sizeof(text));
  const int difference = strcmp(text, expected);
  if (difference != 0) {
    printf("  expected \"%s\", got \"%s\"\n", expected, text);
  }
  return (status == 0 && difference == 0) ? 1 : 0;
}

/**
 * Decodes each of the given texts, which must be refused for the right reason, and
 * the text without the mistake, which must be accepted.
 *
 * @param const struct refused_text *texts
 *   The texts.
 * @param size_t text_count
 *   Their number.
 *
 * @return int
 *   The number of failures.
 */
static int check_refused_texts(const struct refused_text *texts, size_t text_count) {
  int failures = 0;
  for (size_t i = 0; i < text_count; i++) {
    struct json_error error = {.line = 0, .column = 0, .reason = ""};
    struct json *refused = json_decode_with_error(texts[i].text, &error);
    const int is_reason_right = gives_text(&error, texts[i].expected);
    struct json *accepted = json_decode_with_error(texts[i].right_text, &error);
    const int is_right = (refused == NULL && is_reason_right == 1 && accepted != NULL);
    failures += unit_test_report("json_decode_with_error()", is_right, texts[i].expected);
    json_destroy(refused);
    json_destroy(accepted);
  }
  return failures;
}

/**
 * Checks the reasons that belong to values, arrays and objects.
 *
 * @return int
 *   The number of failures.
 */
static int check_structure(void) {
  const struct refused_text texts[] = {
    {"", "1", "line 1, column 1: a value is expected here"},
    {" \n\t ", " \n\t 1", "line 2, column 3: a value is expected here"},
    // A byte order mark in UTF-8 is no white space.
    {"\xEF\xBB\xBF[1]", "[1]", "line 1, column 1: a value is expected here"},
    {"[1,]", "[1,2]", "line 1, column 4: a value is expected here"},
    {"[1,\n tru]", "[1,\n true]", "line 2, column 2: a value is expected here"},
    {"{\"a\":}", "{\"a\":1}", "line 1, column 6: a value is expected here"},
    {"[1 2]", "[1,2]", "line 1, column 4: a comma or ] is expected here"},
    {"[1\r\n,2\r\n 3]", "[1\r\n,2\r\n]", "line 3, column 2: a comma or ] is expected here"},
    {"[[1,2]", "[[1,2]]", "line 1, column 7: a comma or ] is expected here"},
    {"{\"a\":1 \"b\":2}", "{\"a\":1,\"b\":2}", "line 1, column 8: a comma or } is expected here"},
    {"{\"a\":1", "{\"a\":1}", "line 1, column 7: a comma or } is expected here"},
    {"{\"a\":1,}", "{\"a\":1}", "line 1, column 8: a key in double quotes is expected here"},
    {"{a:1}", "{\"a\":1}", "line 1, column 2: a key in double quotes is expected here"},
    {"{\"a\" 1}", "{\"a\" :1}", "line 1, column 6: a colon is expected here"},
    {"{\"a\"=1}", "{\"a\":1}", "line 1, column 5: a colon is expected here"},
    {"[1] x", "[1] ", "line 1, column 5: nothing may follow the value"},
    {"{}\n{}", "{}\n", "line 2, column 1: nothing may follow the value"}
  };
  return check_refused_texts(texts, sizeof(texts) / sizeof(texts[0]));
}

/**
 * Checks the reasons that belong to numbers and strings.
 *
 * @return int
 *   The number of failures.
 */
static int check_numbers_and_strings(void) {
  const struct refused_text texts[] = {
    {"[1,2.5.1]", "[1,2.51]", "line 1, column 4: this is no JSON number"},
    {"[01]", "[10]", "line 1, column 2: this is no JSON number"},
    {"[-]", "[-1]", "line 1, column 2: this is no JSON number"},
    {"[1.]", "[1.0]", "line 1, column 2: this is no JSON number"},
    {"[1e+]", "[1e+1]", "line 1, column 2: this is no JSON number"},
    {"[1,1e309]", "[1,1e308]", "line 1, column 4: the number is too large for a double"},
    {"[-1e99999]", "[-1e-99999]", "line 1, column 2: the number is too large for a double"},
    {"[1,\"ab]", "[1,\"ab\"]", "line 1, column 4: this string never closes"},
    {"[\"ab\\\"]", "[\"ab\\\\\"]", "line 1, column 2: this string never closes"},
    {"[\"a\tb\"]", "[\"a\\tb\"]", "line 1, column 4: a control character in a string needs an escape"},
    {"[\"a\nb\"]", "[\"a\\nb\"]", "line 1, column 4: a control character in a string needs an escape"},
    {"[\"\\n\\x\"]", "[\"\\n\\\\x\"]", "line 1, column 5: JSON has no such escape"},
    {"[\"a\\u12g4\"]", "[\"a\\u1234\"]", "line 1, column 4: four hexadecimal digits must follow \\u"},
    {"[\"\\u0000\"]", "[\"\\u0001\"]", "line 1, column 3: a C text can't hold \\u0000"},
    {"[\"\\ud83d\"]", "[\"\\ud83d\\ude00\"]", "line 1, column 3: the other half of a surrogate pair is missing"},
    {"[\"\\ud83dx\\ude00\"]", "[\"\\ud83d\\ude00\"]", "line 1, column 3: the other half of a surrogate pair is missing"},
    {"[\"\\ud83d\\u0041\"]", "[\"\\ud83d\\ude00\"]", "line 1, column 3: the other half of a surrogate pair is missing"},
    {"[\"\\ude00\"]", "[\"\\ud83d\\ude00\"]", "line 1, column 3: the other half of a surrogate pair is missing"},
    {"{\"a\\q\":1}", "{\"a\\\\q\":1}", "line 1, column 4: JSON has no such escape"}
  };
  return check_refused_texts(texts, sizeof(texts) / sizeof(texts[0]));
}

/**
 * Decodes a text with one level more than allowed.
 *
 * @return int
 *   The number of failures.
 */
static int check_depth(void) {
  char text[JSON_MAX_DEPTH + 2];
  memset(text, '[', JSON_MAX_DEPTH + 1);
  text[JSON_MAX_DEPTH + 1] = '\0';
  struct json_error error = {.line = 0, .column = 0, .reason = ""};
  struct json *refused = json_decode_with_error(text, &error);
  const int is_right = gives_text(&error, "line 1, column 513: arrays and objects lie too deep inside each other");
  json_destroy(refused);
  return unit_test_report("json_decode_with_error()", refused == NULL && is_right == 1, "one level too many");
}

/**
 * Checks the reasons that have no place, and that a success writes no reason.
 *
 * @return int
 *   The number of failures.
 */
static int check_no_place(void) {
  struct json_error error = {.line = 7, .column = 7, .reason = "as before"};
  struct json *tree = json_decode_with_error("[1]", &error);
  int is_right = gives_text(&error, "line 7, column 7: as before");
  int failures = unit_test_report("json_decode_with_error()", tree != NULL && is_right == 1, "a text that is accepted leaves the error alone");
  json_destroy(tree);

  tree = json_decode_with_error(NULL, &error);
  is_right = gives_text(&error, "there is no text");
  failures += unit_test_report("json_decode_with_error()", tree == NULL && error.line == 0 && error.column == 0, "a missing text has no place");
  failures += unit_test_report("json_decode_with_error()", is_right, "a missing text has its reason");
  json_destroy(tree);

  tree = json_decode_with_error("[1", NULL);
  failures += unit_test_report("json_decode_with_error()", tree == NULL, "a text is refused also when nobody wants the reason");
  json_destroy(tree);
  return failures;
}

/**
 * Opens a file with a mistake, one without, and one that isn't there.
 *
 * @return int
 *   The number of failures.
 */
static int check_files(void) {
  struct json_error error = {.line = 0, .column = 0, .reason = ""};
  int status = file_put_contents(ERROR_FILE, "{\n  \"a\": 1,\n  \"b\" 2\n}\n");
  struct json *tree = json_open_with_error(ERROR_FILE, &error);
  int is_right = gives_text(&error, "line 3, column 7: a colon is expected here");
  int failures = unit_test_report("json_open_with_error()", status == 0 && tree == NULL && is_right == 1, "a file with a mistake");
  json_destroy(tree);

  status = file_put_contents(ERROR_FILE, "{\n  \"a\": 1,\n  \"b\": 2\n}\n");
  tree = json_open_with_error(ERROR_FILE, &error);
  failures += unit_test_report("json_open_with_error()", status == 0 && tree != NULL, "the file without the mistake");
  json_destroy(tree);
  (void)remove(ERROR_FILE);

  tree = json_open_with_error(MISSING_FILE, &error);
  const char *system_reason = strerror(ENOENT);
  is_right = gives_text(&error, system_reason);
  failures += unit_test_report("json_open_with_error()", tree == NULL && is_right == 1, "a file that isn't there has the system's reason");
  json_destroy(tree);
  return failures;
}

/**
 * Writes bytes into the file of the checks, and opens it.
 *
 * @param const char *bytes
 *   The bytes. Zero bytes are written like all others.
 * @param size_t length
 *   Their number.
 * @param struct json_error *error
 *   Receives the reason when the file is refused.
 *
 * @return struct json*
 *   The tree, or NULL when the file is refused or can't be written.
 */
static struct json *open_bytes(const char *bytes, size_t length, struct json_error *error) {
  FILE *file = fopen(ERROR_FILE, "wb");
  if (file == NULL) {
    return NULL;
  }
  const size_t written_length = fwrite(bytes, 1, length, file);
  const int close_status = fclose(file);
  if (written_length != length || close_status != 0) {
    return NULL;
  }
  struct json *tree = json_open_with_error(ERROR_FILE, error);
  (void)remove(ERROR_FILE);
  return tree;
}

/**
 * Opens files with a zero byte, which are refused for it, and the same files with a
 * space in its place, which are accepted.
 *
 * @return int
 *   The number of failures.
 */
static int check_zero_bytes(void) {
  // The number of bytes leaves out the closing NUL of the C text only.
  const struct file_with_zero_byte files[] = {
    {"[1]\0", 4, "line 1, column 4: JSON has no zero byte"},
    {"\0[1]", 4, "line 1, column 1: JSON has no zero byte"},
    {"[1]\0\0\n", 6, "line 1, column 4: JSON has no zero byte"},
    {"[\"a\0b\"]", 7, "line 1, column 4: JSON has no zero byte"},
    {"{\"a\0\":1}", 8, "line 1, column 4: JSON has no zero byte"},
    {"{\"a\"\0:1}", 8, "line 1, column 5: JSON has no zero byte"},
    {"{\"a\":\0001}", 8, "line 1, column 6: JSON has no zero byte"},
    {"[1\0,2]", 6, "line 1, column 3: JSON has no zero byte"},
    {"[1,\n2,\n \0 3]", 12, "line 3, column 2: JSON has no zero byte"}
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
    struct json_error error = {.line = 0, .column = 0, .reason = ""};
    struct json *refused = open_bytes(files[i].bytes, files[i].length, &error);
    const int is_reason_right = gives_text(&error, files[i].expected);
    char right_bytes[LARGEST_FILE];
    for (size_t k = 0; k < files[i].length; k++) {
      right_bytes[k] = (files[i].bytes[k] == '\0') ? ' ' : files[i].bytes[k];
    }
    struct json *accepted = open_bytes(right_bytes, files[i].length, &error);
    failures += unit_test_report("json_open_with_error()", refused == NULL && is_reason_right == 1, files[i].expected);
    failures += unit_test_report("json_open_with_error()", accepted != NULL, "the same file with a space instead");
    json_destroy(refused);
    json_destroy(accepted);
  }
  return failures;
}

/**
 * Opens files that are wrong before their zero byte, and one with more than white
 * space after it.
 *
 * @return int
 *   The number of failures.
 */
static int check_mistakes_beside_zero_bytes(void) {
  const struct file_with_zero_byte files[] = {
    {"[1]\0garbage", 11, "line 1, column 4: JSON has no zero byte"},
    {"[1 2]\0", 6, "line 1, column 4: a comma or ] is expected here"},
    {"[1,]\0", 5, "line 1, column 4: a value is expected here"},
    {"[1 2]\n   \0", 10, "line 1, column 4: a comma or ] is expected here"},
    {"[tr\0ue]", 7, "line 1, column 2: a value is expected here"},
    {"[1.\0005]", 6, "line 1, column 2: this is no JSON number"},
    {"[\"a\tb\0\"]", 8, "line 1, column 4: a control character in a string needs an escape"},
    {"[1] x\0", 6, "line 1, column 5: nothing may follow the value"}
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof(files) / sizeof(files[0]); i++) {
    struct json_error error = {.line = 0, .column = 0, .reason = ""};
    struct json *tree = open_bytes(files[i].bytes, files[i].length, &error);
    const int is_reason_right = gives_text(&error, files[i].expected);
    failures += unit_test_report("json_open_with_error()", tree == NULL && is_reason_right == 1, files[i].expected);
    json_destroy(tree);
  }
  struct json *tree = open_bytes("[1]\0", 4, NULL);
  failures += unit_test_report("json_open_with_error()", tree == NULL, "a file with a zero byte is refused also when nobody wants the reason");
  json_destroy(tree);
  return failures;
}

/**
 * Checks json_error_text() with little room and with missing pointers.
 *
 * @return int
 *   The number of failures.
 */
static int check_room(void) {
  const struct json_error error = {.line = 12, .column = 3, .reason = "why"};
  const char expected[] = "line 12, column 3: why";
  char text[] = "**********************";
  int is_right = 1;
  // A text that is cut off keeps its beginning and its closing NUL.
  for (size_t size = 1; size <= sizeof(expected); size++) {
    memset(text, '*', sizeof(text));
    const int status = json_error_text(&error, text, size);
    const int difference = strncmp(text, expected, size - 1);
    const int expected_status = (size == sizeof(expected)) ? 0 : 1;
    if (status != expected_status || difference != 0 || text[size - 1] != '\0') {
      is_right = 0;
    }
    if (size < sizeof(text) && text[size] != '*') {
      is_right = 0;
    }
  }
  int failures = unit_test_report("json_error_text()", is_right, "a text is cut off where the room ends");
  text[0] = '*';
  int status = json_error_text(&error, text, 0);
  failures += unit_test_report("json_error_text()", status == 1 && text[0] == '*', "no room is refused");
  status = json_error_text(NULL, text, sizeof(text));
  failures += unit_test_report("json_error_text()", status == 1 && text[0] == '*', "a missing error is refused");
  status = json_error_text(&error, NULL, sizeof(text));
  failures += unit_test_report("json_error_text()", status == 1, "a missing place for the text is refused");
  return failures;
}

/**
 * Check that a text which is cut ends with a whole letter of UTF-8.
 *
 * @return int
 *   The number of failures.
 */
static int check_cut_letters(void) {
  // One letter with two bytes, one with three, and one with four.
  const struct json_error error = {.line = 0, .column = 0, .reason = "a\xc3\xa9\xe2\x82\xac\xf0\x9f\x98\x80"};
  const char *const starts[] = {"", "a", "a", "a\xc3\xa9", "a\xc3\xa9", "a\xc3\xa9", "a\xc3\xa9\xe2\x82\xac", "a\xc3\xa9\xe2\x82\xac", "a\xc3\xa9\xe2\x82\xac", "a\xc3\xa9\xe2\x82\xac"};
  int failure_count = 0;
  for (size_t size = 1; size <= sizeof(starts) / sizeof(starts[0]); size++) {
    char text[JSON_ERROR_TEXT_SIZE];
    memset(text, '*', sizeof(text));
    int status = json_error_text(&error, text, size);
    failure_count += unit_test_report("json_error_text()", status == 1, "a text without room is cut");
    failure_count += unit_test_text("the start of the text", text, starts[size - 1]);
  }
  char whole_text[JSON_ERROR_TEXT_SIZE] = "";
  size_t length = strlen(error.reason);
  int status = json_error_text(&error, whole_text, length + 1);
  failure_count += unit_test_report("json_error_text()", status == 0, "with room for its last letter, the text is whole");
  return failure_count + unit_test_text("the whole text", whole_text, error.reason);
}

/**
 * Checks the reason that json_encode() leaves in errno, and json_save() with it.
 *
 * @return int
 *   The number of failures.
 */
static int check_encoding(void) {
  errno = 0;
  const char *text = json_encode(NULL);
  int failures = unit_test_report("json_encode()", text == NULL && errno == EINVAL, "without a node");
  struct json *tree = build_nested_arrays(JSON_MAX_DEPTH + 1);
  errno = 0;
  text = json_encode(tree);
  failures += unit_test_report("json_encode()", tree != NULL && text == NULL && errno == EINVAL, "a tree that is too deep");
  errno = 0;
  int status = json_save(tree, ERROR_FILE);
  failures += unit_test_report("json_save()", status == 1 && errno == EINVAL, "a tree that is too deep");
  json_destroy(tree);

  struct json *number = json_number(1.0);
  errno = 0;
  status = json_save(number, MISSING_FOLDER_FILE);
  failures += unit_test_report("json_save()", status == 1 && errno == ENOENT, "into a folder that isn't there");
  errno = 0;
  status = json_save(number, NULL);
  failures += unit_test_report("json_save()", status == 1 && errno == EINVAL, "without a path");
  status = json_save(number, ERROR_FILE);
  failures += unit_test_report("json_save()", status == 0, "a number");
  (void)remove(ERROR_FILE);
  json_destroy(number);
  return failures;
}

/** {@inheritdoc} */
int run_json_error_unit_tests(void) {
  int failures = check_structure();
  failures += check_numbers_and_strings();
  failures += check_depth();
  failures += check_no_place();
  failures += check_files();
  failures += check_zero_bytes();
  failures += check_mistakes_beside_zero_bytes();
  failures += check_room();
  failures += check_encoding();
  failures += check_cut_letters();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
