#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <prng.h>
#include <test.h>
#include "../include/json.h"
#include "json_string_unit_tests.h"

/**
 * The room for a document or a string of these tests.
 */
#define TEXT_SIZE 4096

/**
 * The room for a text whose bytes are shown in the name of a check, and for the
 * name, which has up to three of them. A longer text is cut there.
 */
#define SHOWN_SIZE 128
#define NAME_SIZE 512

/**
 * The first character that may stand in a JSON string without an escape. All
 * characters below it are control characters.
 */
#define FIRST_PRINTABLE 32

/**
 * The number of random strings, and the greatest number of pieces in one.
 */
#define RANDOM_STRING_COUNT 10000
#define RANDOM_PIECE_COUNT 40

/**
 * The start of the random numbers. It draws the same strings in every run.
 */
#define RANDOM_SEED 1

/**
 * One random string in LONG_STRING_STEP is LONG_STRING_FACTOR times as long, so
 * the text around it has to grow.
 */
#define LONG_STRING_STEP 50
#define LONG_STRING_FACTOR 10

/**
 * The greatest length of the strings that are written one by one.
 */
#define LONGEST_WRITTEN_STRING 700

/**
 * The file of the check that saves and opens a string.
 */
static const char *string_file_path = "build/json_string_unit_tests.json";

/**
 * One string as it stands in a JSON text, and what it holds.
 */
struct string_row {

  /**
   * The text between the two quotes.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The characters of the string.
   *
   * @var const char *characters.
   */
  const char *characters;
};

/**
 * Writes a text for the name of a check, with every byte that isn't printable
 * ASCII as <hexadecimal>.
 *
 * @param const char *text
 *   The text, or NULL.
 * @param char *shown
 *   Where it goes, with room for SHOWN_SIZE characters.
 */
static void show_bytes(const char *text, char *shown) {
  if (text == NULL) {
    snprintf(shown, SHOWN_SIZE, "NULL");
    return;
  }
  size_t length = 0;
  shown[0] = '\0';
  // A byte takes up to four characters, and the closing NUL one more.
  for (size_t i = 0; text[i] != '\0' && length + 5 <= SHOWN_SIZE; ++i) {
    const unsigned char byte = (unsigned char)text[i];
    if (byte >= FIRST_PRINTABLE && byte < 127) {
      snprintf(&shown[length], SHOWN_SIZE - length, "%c", byte);
    } else {
      snprintf(&shown[length], SHOWN_SIZE - length, "<%02x>", byte);
    }
    length += strlen(&shown[length]);
  }
}

/**
 * Reports one comparison of two texts.
 *
 * @param const char *name
 *   What was compared.
 * @param const char *input
 *   The input of the case.
 * @param const char *expected
 *   The expected text, or NULL.
 * @param const char *result
 *   The text to check, or NULL.
 *
 * @return int
 *   The number of failed checks.
 */
static int report_text(const char *name, const char *input, const char *expected, const char *result) {
  // Two missing texts are the same, and a missing one differs from any other.
  int same = 0;
  if (expected == NULL || result == NULL) {
    same = (expected == result);
  } else {
    same = (strcmp(expected, result) == 0);
  }
  char shown_input[SHOWN_SIZE];
  char shown_expected[SHOWN_SIZE];
  char shown_result[SHOWN_SIZE];
  show_bytes(input, shown_input);
  show_bytes(expected, shown_expected);
  show_bytes(result, shown_result);
  char check_name[NAME_SIZE];
  snprintf(check_name, sizeof(check_name), "%s is %s (%s)", shown_input, shown_expected, shown_result);
  return unit_test_report(name, same, check_name);
}

/**
 * Reads one string as a value and as a key, and checks its characters.
 *
 * @param const char *text
 *   The text between the two quotes.
 * @param const char *expected
 *   The expected characters, or NULL when the text must be refused.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_read_string(const char *text, const char *expected) {
  int failures = 0;
  char document[TEXT_SIZE];
  // Read the string as the whole document.
  snprintf(document, sizeof(document), "\"%s\"", text);
  struct json *value = json_decode(document);
  const char *characters = json_node_to_text(value);
  failures += report_text("json_decode(): the value", text, expected, characters);
  json_destroy(value);
  // Read the same string as the key of a member.
  snprintf(document, sizeof(document), "{\"%s\":1}", text);
  struct json *member = json_decode(document);
  const struct json *first_member = json_first_child(member);
  const char *key = json_key(first_member);
  failures += report_text("json_decode(): the key", text, expected, key);
  json_destroy(member);
  return failures;
}

/**
 * Checks that every escape gives its character.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_escapes_are_read(void) {
  const struct string_row rows[] = {
    // No escape at all.
    {"", ""},
    {"two words", "two words"},
    // The eight short escapes.
    {"a\\\"b", "a\"b"},
    {"a\\\\b", "a\\b"},
    {"a\\/b", "a/b"},
    {"a\\bb", "a\bb"},
    {"a\\fb", "a\fb"},
    {"a\\nb", "a\nb"},
    {"a\\rb", "a\rb"},
    {"a\\tb", "a\tb"},
    // A backslash that is escaped itself ends there: the letter after it is a
    // letter, and a quote after two of them closes the string.
    {"\\\\n", "\\n"},
    {"\\\\\\\"", "\\\""},
    {"C:\\\\", "C:\\"},
    // Capital and small hexadecimal digits.
    {"\\u00e9", "\xc3\xa9"},
    {"\\u00E9", "\xc3\xa9"},
    {"\\uabCD", "\xea\xaf\x8d"},
    {"\\uafAF", "\xea\xbe\xaf"},
    {"\\u0041\\u0042", "AB"},
    // The characters that would mean something without the escape.
    {"\\u0022", "\""},
    {"\\u005c", "\\"},
    {"\\u005cn", "\\n"},
    {"\\u000a", "\n"},
    // A fifth digit is a character of its own.
    {"\\u00411", "A1"},
    // The limits of UTF-8 with one, two and three bytes.
    {"\\u0001", "\x01"},
    {"\\u007f", "\x7f"},
    {"\\u0080", "\xc2\x80"},
    {"\\u07ff", "\xdf\xbf"},
    {"\\u0800", "\xe0\xa0\x80"},
    {"\\uffff", "\xef\xbf\xbf"},
    // The neighbours of the surrogates.
    {"\\ud7ff", "\xed\x9f\xbf"},
    {"\\ue000", "\xee\x80\x80"},
    // The first pair, the last one, and one between other characters.
    {"\\ud800\\udc00", "\xf0\x90\x80\x80"},
    {"\\udbff\\udfff", "\xf4\x8f\xbf\xbf"},
    {"a\\uD83D\\uDE00b", "a\xf0\x9f\x98\x80" "b"},
    // Bytes above 127 and DEL stay as they are.
    {"caf\xc3\xa9", "caf\xc3\xa9"},
    {"\x7f", "\x7f"}
  };
  const size_t row_count = sizeof(rows) / sizeof(rows[0]);
  int failures = 0;
  for (size_t i = 0; i < row_count; ++i) {
    failures += check_read_string(rows[i].text, rows[i].characters);
  }
  return failures;
}

/**
 * Checks that a string with a wrong escape is refused.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_wrong_escapes_are_refused(void) {
  const char *texts[] = {
    // Letters that are no escape.
    "\\x41", "\\'", "\\0", "\\N", "\\ ", "\\a", "\\v", "\\U0041", "a\\\xc3\xa9",
    // Fewer than four hexadecimal digits.
    "\\u", "\\u1", "\\u12", "\\u123", "\\uZZZZ", "\\u00g0", "\\u000G", "\\u 041", "\\u+041", "\\u-041", "\\u0x41",
    // The characters right before the digits, the capital and the small letters.
    "\\u000/", "\\u000:", "\\u000@", "\\u000`",
    // The character that ends a C text.
    "\\u0000", "a\\u0000b",
    // The first half of a pair without its second one.
    "\\ud800", "\\udbff", "\\ud800a", "\\ud800\\n", "\\ud800\\u0041", "\\ud800\\ud800", "\\ud800\\ue000", "\\ud800\\udbff",
    "\\ud800\\udc0", "\\ud800u\\dc00", "\\ud800xudc00", "\\ud800\\ndc00",
    // The second half without its first one.
    "\\udc00", "\\udfff", "\\udc00\\ud800", "\\udc00\\udc00"
  };
  const size_t text_count = sizeof(texts) / sizeof(texts[0]);
  int failures = 0;
  for (size_t i = 0; i < text_count; ++i) {
    failures += check_read_string(texts[i], NULL);
  }
  return failures;
}

/**
 * Checks that each control character is refused when it isn't escaped, also
 * right after a backslash.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_raw_control_characters_are_refused(void) {
  int failures = 0;
  for (char control = 1; control < FIRST_PRINTABLE; ++control) {
    const char plain[] = {'a', control, 'b', '\0'};
    const char after_backslash[] = {'a', '\\', control, 'b', '\0'};
    failures += check_read_string(plain, NULL);
    failures += check_read_string(after_backslash, NULL);
  }
  return failures;
}

/**
 * Checks that a document whose string never closes is refused.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_open_strings_are_refused(void) {
  const char *documents[] = {
    "\"", "\"a", "\"\\\"", "\"\\", "\"\\\\\\\"", "\"\\u00e9", "\"\\u00e", "\"\\ud800\\", "\"\\ud800\\udc00",
    "[\"a", "[\"a]", "{\"a", "{\"a\\\":1}", "{\"a\":\"b}", "{\"a\":\"b\\\"}"
  };
  const size_t document_count = sizeof(documents) / sizeof(documents[0]);
  int failures = 0;
  for (size_t i = 0; i < document_count; ++i) {
    struct json *decoded = json_decode(documents[i]);
    failures += report_text("json_decode(): the tree", documents[i], NULL, (decoded != NULL) ? "a tree" : NULL);
    json_destroy(decoded);
  }
  return failures;
}

/**
 * Checks that brackets, commas and escaped quotes inside a string stay part of
 * it.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_strings_inside_a_document(void) {
  struct json *decoded = json_decode("{\"a\":\"\\\"}\",\"b\\n\":[\"],\\\\\",\"\\u00e9\"]}");
  int failures = 0;
  // The first member's value holds a quote and a closing brace.
  struct json *first = json_find_node(decoded, "a", '.');
  const char *characters = json_node_to_text(first);
  failures += report_text("json_find_node(): a", "the document", "\"}", characters);
  // The second member is found by its real key, with the line break.
  struct json *list = json_find_node(decoded, "b\n", '.');
  struct json *last = json_find_node_by_index(list, 1);
  characters = json_node_to_text(last);
  failures += report_text("json_find_node_by_index(): the second element of b\\n", "the document", "\xc3\xa9", characters);
  json_destroy(decoded);
  return failures;
}

/**
 * Writes one string as a value and as a key, and checks the texts.
 *
 * @param const char *characters
 *   The characters of the string.
 * @param const char *expected
 *   The expected text between the two quotes.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_written_string(const char *characters, const char *expected) {
  int failures = 0;
  char expected_document[TEXT_SIZE];
  // Write the string as the whole document.
  snprintf(expected_document, sizeof(expected_document), "\"%s\"", expected);
  struct json *value = json_string(characters);
  char *document = json_encode(value);
  failures += report_text("json_encode(): the text", characters, expected_document, document);
  allocator_free(document);
  json_destroy(value);
  // Write the same string as the key of a member.
  snprintf(expected_document, sizeof(expected_document), "{\"%s\":1}", expected);
  struct json *member = json_object();
  struct json *number = json_number(1);
  failures += json_object_add(member, characters, number);
  document = json_encode(member);
  failures += report_text("json_encode(): the text with the key", characters, expected_document, document);
  allocator_free(document);
  json_destroy(member);
  return failures;
}

/**
 * Checks that the characters that need an escape are written as one, and that
 * all others stay as they are.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_escapes_are_written(void) {
  const struct string_row rows[] = {
    {"", ""},
    {"two words", "two words"},
    // The seven short escapes.
    {"say \\\"hi\\\"", "say \"hi\""},
    {"C:\\\\new", "C:\\new"},
    {"\\b\\f\\n\\r\\t", "\b\f\n\r\t"},
    // The other control characters.
    {"\\u0001\\u0002\\u0003\\u0004\\u0005\\u0006\\u0007", "\x01\x02\x03\x04\x05\x06\x07"},
    {"\\u000b\\u000e\\u000f\\u0010\\u0011\\u0012\\u0013", "\x0b\x0e\x0f\x10\x11\x12\x13"},
    {"\\u0014\\u0015\\u0016\\u0017\\u0018\\u0019\\u001a", "\x14\x15\x16\x17\x18\x19\x1a"},
    {"\\u001b\\u001c\\u001d\\u001e\\u001f", "\x1b\x1c\x1d\x1e\x1f"},
    // What needs no escape: a slash, DEL, and UTF-8 with two, three and four
    // bytes.
    {"a/b", "a/b"},
    {"\x7f", "\x7f"},
    {"\xc3\xa9 \xe2\x82\xac \xf0\x9f\x98\x80", "\xc3\xa9 \xe2\x82\xac \xf0\x9f\x98\x80"}
  };
  const size_t row_count = sizeof(rows) / sizeof(rows[0]);
  int failures = 0;
  for (size_t i = 0; i < row_count; ++i) {
    failures += check_written_string(rows[i].characters, rows[i].text);
  }
  return failures;
}

/**
 * Checks strings of every length up to LONGEST_WRITTEN_STRING, each with an
 * escape at its end.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_every_length_is_written(void) {
  char characters[TEXT_SIZE];
  char expected[TEXT_SIZE];
  int wrong_count = 0;
  for (size_t length = 0; length <= LONGEST_WRITTEN_STRING; ++length) {
    // The string: the letter a, length times, and one control character.
    memset(characters, 'a', length);
    memcpy(&characters[length], "\x01", sizeof("\x01"));
    // Its text: the same letters, and the escape.
    expected[0] = '"';
    memset(&expected[1], 'a', length);
    memcpy(&expected[1 + length], "\\u0001\"", sizeof("\\u0001\""));
    struct json *value = json_string(characters);
    char *document = json_encode(value);
    json_destroy(value);
    if (document == NULL || strcmp(document, expected) != 0) {
      printf("  A string of %zu letters and one control character is written wrong.\n", length);
      wrong_count++;
    }
    allocator_free(document);
  }
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "strings of 0 to %d letters and one control character are written right", LONGEST_WRITTEN_STRING);
  return unit_test_report("json_encode()", wrong_count == 0, name);
}

/**
 * Checks that a string with escapes is the same after json_save() and
 * json_open().
 *
 * @return int
 *   The number of failed checks.
 */
static int check_saved_string(void) {
  const char *characters = "say \"hi\"\n\x01 C:\\ \xc3\xa9";
  struct json *value = json_string(characters);
  const int status = json_save(value, string_file_path);
  json_destroy(value);
  int failures = unit_test_report("json_save()", status == 0, "a string with escapes is saved");
  struct json *opened = json_open(string_file_path);
  const char *result = json_node_to_text(opened);
  failures += report_text("json_open(): the saved value", characters, characters, result);
  json_destroy(opened);
  return failures;
}

/**
 * Fills a buffer with a random string.
 *
 * Each piece is a control character, a character that means something in JSON,
 * a letter with an accent, or a printable character.
 *
 * @param struct prng *prng
 *   The generator of the random numbers.
 * @param const size_t piece_count
 *   The number of pieces.
 * @param char *string
 *   The buffer, with room for 4 bytes for each piece and the closing NUL.
 */
static void fill_random_string(struct prng *prng, const size_t piece_count, char *string) {
  const char *special_pieces[] = {"\"", "\\", "/", "u", "\\u", "\xc3\xa9", "\xc3\xb1", "\xe2\x82\xac", "\xf0\x9f\x98\x80", "\x7f"};
  const size_t special_count = sizeof(special_pieces) / sizeof(special_pieces[0]);
  size_t length = 0;
  for (size_t i = 0; i < piece_count; ++i) {
    const uint64_t kind = prng_next_below(prng, 3);
    if (kind == 0) {
      string[length] = (char)(1 + prng_next_below(prng, FIRST_PRINTABLE - 1));
      length++;
    } else if (kind == 1) {
      const uint64_t special = prng_next_below(prng, special_count);
      const char *piece = special_pieces[special];
      const size_t piece_length = strlen(piece);
      memcpy(&string[length], piece, piece_length);
      length += piece_length;
    } else {
      string[length] = (char)(FIRST_PRINTABLE + prng_next_below(prng, 95));
      length++;
    }
  }
  string[length] = '\0';
}

/**
 * Writes one string as a key and as its value, reads both back, and compares.
 *
 * @param const char *string
 *   The string.
 *
 * @return int
 *   0 when both are the same, otherwise 1.
 */
static int check_string_round_trip(const char *string) {
  struct json *member = json_object();
  struct json *text = json_string(string);
  int refused_count = json_object_add(member, string, text);
  char *document = json_encode(member);
  json_destroy(member);
  struct json *decoded = json_decode(document);
  allocator_free(document);
  const struct json *value = json_first_child(decoded);
  const char *key = json_key(value);
  const char *characters = json_node_to_text(value);
  int is_same = 0;
  if (refused_count == 0 && key != NULL && characters != NULL) {
    is_same = (strcmp(key, string) == 0 && strcmp(characters, string) == 0);
  }
  json_destroy(decoded);
  if (is_same == 1) {
    return 0;
  }
  char shown_string[SHOWN_SIZE];
  show_bytes(string, shown_string);
  return unit_test_report("json_decode(): a random string is the same", 0, shown_string);
}

/**
 * Checks that random strings are the same after they were written and read.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_random_strings(void) {
  struct prng *prng = prng_create(RANDOM_SEED);
  if (prng == NULL) {
    return unit_test_report("prng_create()", 0, "there is a generator");
  }
  char string[TEXT_SIZE];
  int wrong_count = 0;
  for (size_t i = 0; i < RANDOM_STRING_COUNT; ++i) {
    size_t piece_count = (size_t)prng_next_below(prng, RANDOM_PIECE_COUNT + 1);
    if (i % LONG_STRING_STEP == 0) {
      piece_count *= LONG_STRING_FACTOR;
    }
    fill_random_string(prng, piece_count, string);
    wrong_count += check_string_round_trip(string);
  }
  prng_destroy(prng);
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "%d random strings are the same after they were written and read", RANDOM_STRING_COUNT);
  return unit_test_report("json_decode()", wrong_count == 0, name);
}

/** {@inheritdoc} */
int run_json_string_unit_tests(void) {
  // Every check runs, also after one that failed.
  int (*checks[])(void) = {
    check_escapes_are_read,
    check_wrong_escapes_are_refused,
    check_raw_control_characters_are_refused,
    check_open_strings_are_refused,
    check_strings_inside_a_document,
    check_escapes_are_written,
    check_every_length_is_written,
    check_saved_string,
    check_random_strings
  };
  const size_t check_count = sizeof(checks) / sizeof(checks[0]);
  int failures = 0;
  for (size_t i = 0; i < check_count; ++i) {
    failures += checks[i]();
  }
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
