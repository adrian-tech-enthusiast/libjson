#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include "../include/json.h"
#include "json_string_unit_tests.h"

/**
 * The room for a document or a string of these tests.
 */
#define TEXT_SIZE 4096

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
 * Prints a text, with every byte that isn't printable ASCII as <hexadecimal>.
 *
 * @param const char *text
 *   The text, or NULL.
 */
static void print_bytes(const char *text) {
  if (text == NULL) {
    printf("NULL");
    return;
  }
  for (size_t i = 0; text[i] != '\0'; ++i) {
    const unsigned char byte = (unsigned char)text[i];
    if (byte >= FIRST_PRINTABLE && byte < 127) {
      printf("%c", text[i]);
    } else {
      printf("<%02x>", byte);
    }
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
 *   EXIT_SUCCESS if both texts are the same, otherwise EXIT_FAILURE.
 */
static int report_text(const char *name, const char *input, const char *expected, const char *result) {
  // Two missing texts are the same, and a missing one differs from any other.
  int same = 0;
  if (expected == NULL || result == NULL) {
    same = (expected == result);
  } else {
    same = (strcmp(expected, result) == 0);
  }
  printf("%s: %s of ", (same != 0) ? "Test Passed" : "Test Failed", name);
  print_bytes(input);
  printf(" is ");
  print_bytes(result);
  if (same == 0) {
    printf(", expected ");
    print_bytes(expected);
  }
  printf("\n");
  return (same != 0) ? EXIT_SUCCESS : EXIT_FAILURE;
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
 *   EXIT_SUCCESS if both are as expected, otherwise EXIT_FAILURE.
 */
static int check_read_string(const char *text, const char *expected) {
  int exit_status = EXIT_SUCCESS;
  char document[TEXT_SIZE];
  // Read the string as the whole document.
  snprintf(document, sizeof(document), "\"%s\"", text);
  struct json *value = json_decode(document);
  const char *characters = (value != NULL) ? (const char *)value->value : NULL;
  if (report_text("the value", text, expected, characters) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  json_destroy(value);
  // Read the same string as the key of a member.
  snprintf(document, sizeof(document), "{\"%s\":1}", text);
  struct json *member = json_decode(document);
  const char *key = (member != NULL) ? member->key : NULL;
  if (report_text("the key", text, expected, key) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  json_destroy(member);
  return exit_status;
}

/**
 * Checks that every escape gives its character.
 *
 * @return int
 *   EXIT_SUCCESS if every row is as expected, otherwise EXIT_FAILURE.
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
  int exit_status = EXIT_SUCCESS;
  for (size_t i = 0; i < row_count; ++i) {
    if (check_read_string(rows[i].text, rows[i].characters) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  return exit_status;
}

/**
 * Checks that a string with a wrong escape is refused.
 *
 * @return int
 *   EXIT_SUCCESS if every string is refused, otherwise EXIT_FAILURE.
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
    "\\udc00", "\\udfff", "\\udc00\\ud800"
  };
  const size_t text_count = sizeof(texts) / sizeof(texts[0]);
  int exit_status = EXIT_SUCCESS;
  for (size_t i = 0; i < text_count; ++i) {
    if (check_read_string(texts[i], NULL) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  return exit_status;
}

/**
 * Checks that each control character is refused when it isn't escaped, also
 * right after a backslash.
 *
 * @return int
 *   EXIT_SUCCESS if every string is refused, otherwise EXIT_FAILURE.
 */
static int check_raw_control_characters_are_refused(void) {
  int exit_status = EXIT_SUCCESS;
  for (char control = 1; control < FIRST_PRINTABLE; ++control) {
    const char plain[] = {'a', control, 'b', '\0'};
    const char after_backslash[] = {'a', '\\', control, 'b', '\0'};
    if (check_read_string(plain, NULL) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
    if (check_read_string(after_backslash, NULL) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  return exit_status;
}

/**
 * Checks that a document whose string never closes is refused.
 *
 * @return int
 *   EXIT_SUCCESS if every document is refused, otherwise EXIT_FAILURE.
 */
static int check_open_strings_are_refused(void) {
  const char *documents[] = {
    "\"", "\"a", "\"\\\"", "\"\\", "\"\\\\\\\"", "\"\\u00e9", "\"\\u00e", "\"\\ud800\\", "\"\\ud800\\udc00",
    "[\"a", "[\"a]", "{\"a", "{\"a\\\":1}", "{\"a\":\"b}", "{\"a\":\"b\\\"}"
  };
  const size_t document_count = sizeof(documents) / sizeof(documents[0]);
  int exit_status = EXIT_SUCCESS;
  for (size_t i = 0; i < document_count; ++i) {
    struct json *decoded = json_decode(documents[i]);
    if (report_text("the tree", documents[i], NULL, (decoded != NULL) ? "a tree" : NULL) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
    json_destroy(decoded);
  }
  return exit_status;
}

/**
 * Checks that brackets, commas and escaped quotes inside a string stay part of
 * it.
 *
 * @return int
 *   EXIT_SUCCESS if both values are as expected, otherwise EXIT_FAILURE.
 */
static int check_strings_inside_a_document(void) {
  struct json *decoded = json_decode("{\"a\":\"\\\"}\",\"b\\n\":[\"],\\\\\",\"\\u00e9\"]}");
  int exit_status = EXIT_SUCCESS;
  // The first member's value holds a quote and a closing brace.
  struct json *first = json_find_node(decoded, "a", '.');
  const char *characters = (first != NULL) ? (const char *)first->value : NULL;
  if (report_text("a", "the document", "\"}", characters) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // The second member is found by its real key, with the line break.
  struct json *list = json_find_node(decoded, "b\n", '.');
  struct json *last = json_find_node_by_index(list, 1);
  characters = (last != NULL) ? (const char *)last->value : NULL;
  if (report_text("the second element of b\\n", "the document", "\xc3\xa9", characters) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  json_destroy(decoded);
  return exit_status;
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
 *   EXIT_SUCCESS if both texts are as expected, otherwise EXIT_FAILURE.
 */
static int check_written_string(const char *characters, const char *expected) {
  int exit_status = EXIT_SUCCESS;
  char expected_document[TEXT_SIZE];
  // Write the string as the whole document.
  snprintf(expected_document, sizeof(expected_document), "\"%s\"", expected);
  struct json *value = json_string(characters);
  char *document = json_encode(value);
  if (report_text("the text", characters, expected_document, document) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  allocator_free(document);
  json_destroy(value);
  // Write the same string as the key of a member.
  snprintf(expected_document, sizeof(expected_document), "{\"%s\":1}", expected);
  struct json *member = json_object_number(characters, 1);
  document = json_encode(member);
  if (report_text("the text with the key", characters, expected_document, document) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  allocator_free(document);
  json_destroy(member);
  return exit_status;
}

/**
 * Checks that the characters that need an escape are written as one, and that
 * all others stay as they are.
 *
 * @return int
 *   EXIT_SUCCESS if every text is as expected, otherwise EXIT_FAILURE.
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
  int exit_status = EXIT_SUCCESS;
  for (size_t i = 0; i < row_count; ++i) {
    if (check_written_string(rows[i].characters, rows[i].text) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  return exit_status;
}

/**
 * Checks strings of every length up to LONGEST_WRITTEN_STRING, each with an
 * escape at its end.
 *
 * @return int
 *   EXIT_SUCCESS if every text is as expected, otherwise EXIT_FAILURE.
 */
static int check_every_length_is_written(void) {
  char characters[TEXT_SIZE];
  char expected[TEXT_SIZE];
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
      printf("Test Failed: a string of %zu letters and one control character is written wrong.\n", length);
      allocator_free(document);
      return EXIT_FAILURE;
    }
    allocator_free(document);
  }
  printf("Test Passed: strings of 0 to %d letters and one control character are written right.\n", LONGEST_WRITTEN_STRING);
  return EXIT_SUCCESS;
}

/**
 * Checks that a string with escapes is the same after json_save() and
 * json_open().
 *
 * @return int
 *   EXIT_SUCCESS if the string is the same, otherwise EXIT_FAILURE.
 */
static int check_saved_string(void) {
  const char *characters = "say \"hi\"\n\x01 C:\\ \xc3\xa9";
  struct json *value = json_string(characters);
  if (value == NULL) {
    printf("Test Failed: the string to save could not be created.\n");
    return EXIT_FAILURE;
  }
  int saved = json_save(value, string_file_path);
  json_destroy(value);
  if (saved != 0) {
    printf("Test Failed: json_save() did not save %s.\n", string_file_path);
    return EXIT_FAILURE;
  }
  struct json *opened = json_open(string_file_path);
  const char *result = (opened != NULL) ? (const char *)opened->value : NULL;
  int exit_status = report_text("the saved and opened value", characters, characters, result);
  json_destroy(opened);
  return exit_status;
}

/**
 * Draws the next number of the xorshift64 generator.
 *
 * @param uint64_t *state
 *   The state of the generator, never 0.
 * @param const size_t limit
 *   The number to stay below, greater than 0.
 *
 * @return size_t
 *   A number from 0 to limit - 1.
 */
static size_t draw_below(uint64_t *state, const size_t limit) {
  *state ^= *state << 13;
  *state ^= *state >> 7;
  *state ^= *state << 17;
  return (size_t)(*state % limit);
}

/**
 * Fills a buffer with a random string.
 *
 * Each piece is a control character, a character that means something in JSON,
 * a letter with an accent, or a printable character.
 *
 * @param uint64_t *state
 *   The state of the generator.
 * @param const size_t piece_count
 *   The number of pieces.
 * @param char *string
 *   The buffer, with room for 4 bytes for each piece and the closing NUL.
 */
static void fill_random_string(uint64_t *state, const size_t piece_count, char *string) {
  const char *special_pieces[] = {"\"", "\\", "/", "u", "\\u", "\xc3\xa9", "\xc3\xb1", "\xe2\x82\xac", "\xf0\x9f\x98\x80", "\x7f"};
  const size_t special_count = sizeof(special_pieces) / sizeof(special_pieces[0]);
  size_t length = 0;
  for (size_t i = 0; i < piece_count; ++i) {
    // A single character stands in a text of its own.
    char character[] = {'\0', '\0'};
    const char *piece = character;
    const size_t kind = draw_below(state, 3);
    if (kind == 0) {
      character[0] = (char)(1 + draw_below(state, FIRST_PRINTABLE - 1));
    } else if (kind == 1) {
      piece = special_pieces[draw_below(state, special_count)];
    } else {
      character[0] = (char)(FIRST_PRINTABLE + draw_below(state, 95));
    }
    const size_t piece_length = strlen(piece);
    memcpy(&string[length], piece, piece_length);
    length += piece_length;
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
 *   EXIT_SUCCESS if both are the same, otherwise EXIT_FAILURE.
 */
static int check_string_round_trip(const char *string) {
  struct json *member = json_object_string(string, string);
  char *document = json_encode(member);
  json_destroy(member);
  struct json *decoded = json_decode(document);
  allocator_free(document);
  if (decoded == NULL) {
    printf("Test Failed: the text of a random string isn't read back: ");
    print_bytes(string);
    printf("\n");
    return EXIT_FAILURE;
  }
  const struct json *value = (const struct json *)decoded->value;
  const int same_key = (strcmp(decoded->key, string) == 0);
  const int same_value = (value->type == JSON_STRING && strcmp((const char *)value->value, string) == 0);
  json_destroy(decoded);
  if (same_key == 0 || same_value == 0) {
    printf("Test Failed: a random string changed on its way: ");
    print_bytes(string);
    printf("\n");
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}

/**
 * Checks that random strings are the same after they were written and read.
 *
 * @return int
 *   EXIT_SUCCESS if every string is the same, otherwise EXIT_FAILURE.
 */
static int check_random_strings(void) {
  // A fixed seed draws the same strings in every run.
  uint64_t state = 0x9E3779B97F4A7C15ULL;
  char string[TEXT_SIZE];
  for (size_t i = 0; i < RANDOM_STRING_COUNT; ++i) {
    size_t piece_count = draw_below(&state, RANDOM_PIECE_COUNT + 1);
    if (i % LONG_STRING_STEP == 0) {
      piece_count *= LONG_STRING_FACTOR;
    }
    fill_random_string(&state, piece_count, string);
    if (check_string_round_trip(string) == EXIT_FAILURE) {
      return EXIT_FAILURE;
    }
  }
  printf("Test Passed: %d random strings are the same after they were written and read.\n", RANDOM_STRING_COUNT);
  return EXIT_SUCCESS;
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
  int exit_status = EXIT_SUCCESS;
  for (size_t i = 0; i < check_count; ++i) {
    if (checks[i]() == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  return exit_status;
}
