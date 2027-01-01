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
 * @file json_string_unit_tests.c
 * @brief The tests of strings and their escapes.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <prng.h>
#include <test.h>
#include "json_string_unit_tests.h"
#include "tree_checks.h"

/**
 * Room for each string and each text of these tests.
 */
#define TEXT_SIZE 4096

/**
 * The greatest length that is tried one by one. The first room of a text is smaller, so
 * some of these strings end right where it grows.
 */
#define GREATEST_TRIED_LENGTH 700

/**
 * The random strings: how many there are, how many pieces they have at most, and which
 * ones are ten times as long.
 */
#define RANDOM_STRING_COUNT 10000
#define MOST_PIECES 40
#define LONG_STRING_STEP 50

/**
 * The first character that JSON takes without an escape, and how many there are in ASCII.
 */
#define FIRST_PRINTABLE 32
#define PRINTABLE_COUNT 95

/**
 * The file for a saved string.
 */
#define STRING_FILE "string.json"

/**
 * A string as JSON writes it, and as C has it.
 */
struct string_pair {

  /**
   * What stands between the quotes.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The characters that it means.
   *
   * @var const char *characters.
   */
  const char *characters;
};

/**
 * Check a string that is read as a value.
 *
 * @param const char *name
 *   What the string is, for the report.
 * @param const char *text
 *   What stands between the quotes.
 * @param const char *expected
 *   Its characters; NULL when it has to be refused.
 *
 * @return size_t
 *   0 when they are right; otherwise 1.
 */
static size_t check_read_value(const char *name, const char *text, const char *expected) {
  char document[TEXT_SIZE];
  (void)snprintf(document, sizeof(document), "\"%s\"", text);
  struct json *value = json_decode(document);
  const char *characters = json_node_to_text(value);
  char value_name[NAME_SIZE];
  (void)snprintf(value_name, sizeof(value_name), "the value '%s'", name);
  size_t failure_count = unit_test_text(value_name, characters, expected);
  json_destroy(value);
  return failure_count;
}

/**
 * Check a string that is read as a key.
 *
 * @param const char *name
 *   What the string is, for the report.
 * @param const char *text
 *   What stands between the quotes.
 * @param const char *expected
 *   Its characters; NULL when it has to be refused.
 *
 * @return size_t
 *   0 when they are right; otherwise 1.
 */
static size_t check_read_key(const char *name, const char *text, const char *expected) {
  char document[TEXT_SIZE];
  (void)snprintf(document, sizeof(document), "{\"%s\":1}", text);
  struct json *object = json_decode(document);
  const struct json *member = json_first_child(object);
  const char *key = json_key(member);
  char key_name[NAME_SIZE];
  (void)snprintf(key_name, sizeof(key_name), "the key '%s'", name);
  size_t failure_count = unit_test_text(key_name, key, expected);
  json_destroy(object);
  return failure_count;
}

/**
 * Check a string that is read, as a value and as a key.
 *
 * @param const char *name
 *   What the string is, for the report.
 * @param const char *text
 *   What stands between the quotes.
 * @param const char *expected
 *   Its characters; NULL when it has to be refused.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_read_string(const char *name, const char *text, const char *expected) {
  return check_read_value(name, text, expected) + check_read_key(name, text, expected);
}

/**
 * Check every escape, and the characters at the ends of each length of UTF-8.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_read_escapes(void) {
  const struct string_pair pairs[] = {
    {"", ""},
    {"two words", "two words"},
    {"a\\\"b", "a\"b"},
    {"a\\\\b", "a\\b"},
    {"a\\/b", "a/b"},
    {"a\\bb", "a\bb"},
    {"a\\fb", "a\fb"},
    {"a\\nb", "a\nb"},
    {"a\\rb", "a\rb"},
    {"a\\tb", "a\tb"},
    {"\\\\n", "\\n"},
    {"\\\\\\\"", "\\\""},
    {"C:\\\\", "C:\\"},
    {"\\u00e9", "\xc3\xa9"},
    {"\\u00E9", "\xc3\xa9"},
    {"\\uabCD", "\xea\xaf\x8d"},
    {"\\uafAF", "\xea\xbe\xaf"},
    {"\\u0041\\u0042", "AB"},
    {"\\u0022", "\""},
    {"\\u005c", "\\"},
    {"\\u005cn", "\\n"},
    {"\\u000a", "\n"},
    {"\\u00411", "A1"},
    {"\\u0001", "\x01"},
    {"\\u007f", "\x7f"},
    {"\\u0080", "\xc2\x80"},
    {"\\u07ff", "\xdf\xbf"},
    {"\\u0800", "\xe0\xa0\x80"},
    {"\\uffff", "\xef\xbf\xbf"},
    {"\\ud7ff", "\xed\x9f\xbf"},
    {"\\ue000", "\xee\x80\x80"},
    {"\\ud800\\udc00", "\xf0\x90\x80\x80"},
    {"\\udbff\\udfff", "\xf4\x8f\xbf\xbf"},
    {"a\\uD83D\\uDE00b", "a\xf0\x9f\x98\x80" "b"},
    {"caf\xc3\xa9", "caf\xc3\xa9"},
    {"\x7f", "\x7f"},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(pairs) / sizeof(pairs[0]); i++) {
    failure_count += check_read_string(pairs[i].text, pairs[i].text, pairs[i].characters);
  }
  return failure_count;
}

/**
 * Check strings that have to be refused.
 *
 * @param const char *const *texts
 *   What stands between the quotes of each one.
 * @param size_t text_count
 *   Their number.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_strings(const char *const *texts, size_t text_count) {
  size_t failure_count = 0;
  for (size_t i = 0; i < text_count; i++) {
    failure_count += check_read_string(texts[i], texts[i], NULL);
  }
  return failure_count;
}

/**
 * Check escapes that JSON doesn't have, wrong digits, and the zero byte.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_wrong_escapes(void) {
  const char *const letters[] = {"\\x41", "\\'", "\\0", "\\N", "\\ ", "\\a", "\\v", "\\U0041", "a\\\xc3\xa9"};
  size_t failure_count = check_refused_strings(letters, sizeof(letters) / sizeof(letters[0]));
  const char *const lengths[] = {"\\u", "\\u1", "\\u12", "\\u123"};
  failure_count += check_refused_strings(lengths, sizeof(lengths) / sizeof(lengths[0]));

  // The last four are the neighbors of 0, 9, A and a in ASCII.
  const char *const digits[] = {"\\uZZZZ", "\\u00g0", "\\u000G", "\\u 041", "\\u+041", "\\u-041", "\\u0x41", "\\u000/", "\\u000:", "\\u000@", "\\u000`"};
  failure_count += check_refused_strings(digits, sizeof(digits) / sizeof(digits[0]));
  const char *const zeros[] = {"\\u0000", "a\\u0000b"};
  return failure_count + check_refused_strings(zeros, sizeof(zeros) / sizeof(zeros[0]));
}

/**
 * Check halves of surrogate pairs that stand alone, or in the wrong order.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_wrong_surrogates(void) {
  const char *const first_halves[] = {"\\ud800", "\\udbff", "\\ud800a", "\\ud800\\n", "\\ud800\\u0041", "\\ud800\\ud800", "\\ud800\\ue000", "\\ud800\\udbff"};
  size_t failure_count = check_refused_strings(first_halves, sizeof(first_halves) / sizeof(first_halves[0]));
  const char *const cut_pairs[] = {"\\ud800\\udc0", "\\ud800u\\dc00", "\\ud800xudc00", "\\ud800\\ndc00"};
  failure_count += check_refused_strings(cut_pairs, sizeof(cut_pairs) / sizeof(cut_pairs[0]));
  const char *const second_halves[] = {"\\udc00", "\\udfff", "\\udc00\\ud800", "\\udc00\\udc00"};
  return failure_count + check_refused_strings(second_halves, sizeof(second_halves) / sizeof(second_halves[0]));
}

/**
 * Check control characters without an escape, alone and behind a backslash.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_raw_control_characters(void) {
  size_t failure_count = 0;
  for (char control = 1; control < FIRST_PRINTABLE; control++) {
    char name[NAME_SIZE];
    const char plain[] = {'a', control, 'b', '\0'};
    (void)snprintf(name, sizeof(name), "a<%d>b", control);
    failure_count += check_read_string(name, plain, NULL);
    const char after_backslash[] = {'a', '\\', control, 'b', '\0'};
    (void)snprintf(name, sizeof(name), "a\\<%d>b", control);
    failure_count += check_read_string(name, after_backslash, NULL);
  }
  return failure_count;
}

/**
 * Check strings without a quote at their end.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_open_strings(void) {
  const char *const values[] = {"\"", "\"a", "\"\\\"", "\"\\", "\"\\\\\\\"", "\"\\u00e9", "\"\\u00e", "\"\\ud800\\", "\"\\ud800\\udc00"};
  size_t failure_count = check_refused_documents("an open string", values, sizeof(values) / sizeof(values[0]));
  const char *const inner_strings[] = {"[\"a", "[\"a]", "{\"a", "{\"a\\\":1}", "{\"a\":\"b}", "{\"a\":\"b\\\"}"};
  return failure_count + check_refused_documents("an open string inside", inner_strings, sizeof(inner_strings) / sizeof(inner_strings[0]));
}

/**
 * Check strings that hold what stands between two values: a quote, a bracket, a comma.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_strings_with_marks(void) {
  struct json *tree = json_decode("{\"a\":\"\\\"}\",\"b\\n\":[\"],\\\\\",\"\\u00e9\"]}");
  const struct json *first = json_find_node(tree, "a", '.');
  const char *characters = json_node_to_text(first);
  size_t failure_count = unit_test_text("the member a", characters, "\"}");
  const struct json *list = json_find_node(tree, "b\n", '.');
  const struct json *last = json_find_node_by_index(list, 1);
  characters = json_node_to_text(last);
  failure_count += unit_test_text("the second element of the member b\\n", characters, "\xc3\xa9");
  json_destroy(tree);
  return failure_count;
}

/**
 * Check a string that is written, as a value and as a key.
 *
 * @param const struct string_pair *pair
 *   The string, and what has to stand between the quotes.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_written_string(const struct string_pair *pair) {
  char expected[TEXT_SIZE];
  (void)snprintf(expected, sizeof(expected), "\"%s\"", pair->text);
  struct json *value = json_string(pair->characters);
  size_t failure_count = check_tree_text(expected, value, expected);
  json_destroy(value);

  (void)snprintf(expected, sizeof(expected), "{\"%s\":1}", pair->text);
  struct json *object = json_object();
  struct json *number = json_number(1);
  failure_count += json_object_add(object, pair->characters, number);
  failure_count += check_tree_text(expected, object, expected);
  json_destroy(object);
  return failure_count;
}

/**
 * Check the escape of each control character, and what is written as it is.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_written_escapes(void) {
  const struct string_pair pairs[] = {
    {"", ""},
    {"two words", "two words"},
    {"say \\\"hi\\\"", "say \"hi\""},
    {"C:\\\\new", "C:\\new"},
    {"\\b\\f\\n\\r\\t", "\b\f\n\r\t"},
    {"\\u0001\\u0002\\u0003\\u0004\\u0005\\u0006\\u0007", "\x01\x02\x03\x04\x05\x06\x07"},
    {"\\u000b\\u000e\\u000f\\u0010\\u0011\\u0012\\u0013", "\x0b\x0e\x0f\x10\x11\x12\x13"},
    {"\\u0014\\u0015\\u0016\\u0017\\u0018\\u0019\\u001a", "\x14\x15\x16\x17\x18\x19\x1a"},
    {"\\u001b\\u001c\\u001d\\u001e\\u001f", "\x1b\x1c\x1d\x1e\x1f"},
    {"a/b", "a/b"},
    {"\x7f", "\x7f"},
    {"\xc3\xa9 \xe2\x82\xac \xf0\x9f\x98\x80", "\xc3\xa9 \xe2\x82\xac \xf0\x9f\x98\x80"},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(pairs) / sizeof(pairs[0]); i++) {
    failure_count += check_written_string(&pairs[i]);
  }
  return failure_count;
}

/**
 * Tell whether a string of letters with one control character at its end is written right.
 *
 * @param size_t length
 *   The number of letters.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int is_length_written(size_t length) {
  char characters[TEXT_SIZE];
  memset(characters, 'a', length);
  memcpy(&characters[length], "\x01", sizeof("\x01"));
  char expected[TEXT_SIZE];
  expected[0] = '"';
  memset(&expected[1], 'a', length);
  memcpy(&expected[1 + length], "\\u0001\"", sizeof("\\u0001\""));

  struct json *value = json_string(characters);
  char *text = json_encode(value);
  json_destroy(value);
  int is_same = text != NULL && strcmp(text, expected) == 0;
  allocator_free(text);
  return is_same;
}

/**
 * Check strings of every length up to the greatest one.
 *
 * @return size_t
 *   0 when each one is written right; otherwise 1.
 */
static size_t check_every_length(void) {
  int wrong_count = 0;
  for (size_t length = 0; length <= GREATEST_TRIED_LENGTH; length++) {
    if (!is_length_written(length)) {
      printf("  A string of %zu letters and one control character is written wrong.\n", length);
      wrong_count++;
    }
  }
  return unit_test_report("json_encode()", "strings of every length are written right", wrong_count == 0);
}

/**
 * Check a string with escapes that goes through a file.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_saved_string(void) {
  const char *characters = "say \"hi\"\n\x01 C:\\ \xc3\xa9";
  struct json *value = json_string(characters);
  size_t failure_count = json_save(value, STRING_FILE);
  json_destroy(value);
  struct json *opened = json_open(STRING_FILE);
  const char *opened_characters = json_node_to_text(opened);
  failure_count += unit_test_text("a string from a file", opened_characters, characters);
  json_destroy(opened);
  failure_count += (remove(STRING_FILE) != 0);
  return failure_count;
}

/**
 * Write one random piece of a string: a control character, a special one, or any of ASCII.
 *
 * @param struct prng *prng
 *   The generator.
 * @param char *string
 *   Receives the piece, without a zero byte behind it. It has at most four bytes.
 *
 * @return size_t
 *   The number of its bytes.
 */
static size_t write_random_piece(struct prng *prng, char *string) {
  const char *const special_pieces[] = {"\"", "\\", "/", "u", "\\u", "\xc3\xa9", "\xc3\xb1", "\xe2\x82\xac", "\xf0\x9f\x98\x80", "\x7f"};
  uint64_t kind = prng_next_below(prng, 3);
  if (kind == 0) {
    string[0] = (char)(1 + prng_next_below(prng, FIRST_PRINTABLE - 1));
    return 1;
  }
  if (kind == 1) {
    string[0] = (char)(FIRST_PRINTABLE + prng_next_below(prng, PRINTABLE_COUNT));
    return 1;
  }

  uint64_t position = prng_next_below(prng, sizeof(special_pieces) / sizeof(special_pieces[0]));
  size_t length = strlen(special_pieces[position]);
  memcpy(string, special_pieces[position], length);
  return length;
}

/**
 * Tell whether a string is the same after it was written and read, as a key and as a value.
 *
 * @param const char *string
 *   The string.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int is_string_kept(const char *string) {
  struct json *object = json_object();
  struct json *value = json_string(string);
  (void)json_object_add(object, string, value); // Without it, no member is found below.
  char *text = json_encode(object);
  json_destroy(object);
  struct json *decoded = json_decode(text);
  allocator_free(text);
  const struct json *member = json_first_child(decoded);
  const char *key = json_key(member);
  const char *characters = json_node_to_text(member);
  int is_kept = 0;
  if (key != NULL && characters != NULL) {
    is_kept = strcmp(key, string) == 0 && strcmp(characters, string) == 0;
  }
  json_destroy(decoded);
  return is_kept;
}

/**
 * Check random strings. The generator starts with the same number in each run.
 *
 * @return size_t
 *   0 when each one is kept; otherwise 1.
 */
static size_t check_random_strings(void) {
  struct prng *prng = prng_create(1);
  if (prng == NULL) {
    return unit_test_report("prng_create()", "there is a generator", false);
  }

  int wrong_count = 0;
  for (int i = 0; i < RANDOM_STRING_COUNT; i++) {
    char string[TEXT_SIZE];
    size_t length = 0;
    uint64_t piece_count = prng_next_below(prng, MOST_PIECES + 1);
    piece_count *= (i % LONG_STRING_STEP == 0) ? 10 : 1;
    for (uint64_t piece = 0; piece < piece_count; piece++) {
      length += write_random_piece(prng, &string[length]);
    }
    string[length] = '\0';
    if (!is_string_kept(string)) {
      printf("  The random string %d isn't the same afterwards.\n", i);
      wrong_count++;
    }
  }
  prng_destroy(prng);
  return unit_test_report("json_decode()", "random strings are the same after they were written and read", wrong_count == 0);
}

/** {@inheritdoc} */
size_t run_json_string_unit_tests(void) {
  size_t failure_count = check_read_escapes();
  failure_count += check_wrong_escapes();
  failure_count += check_wrong_surrogates();
  failure_count += check_raw_control_characters();
  failure_count += check_open_strings();
  failure_count += check_strings_with_marks();
  failure_count += check_written_escapes();
  failure_count += check_every_length();
  failure_count += check_saved_string();
  failure_count += check_random_strings();
  return failure_count;
}
