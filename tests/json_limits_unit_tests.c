#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <test.h>
#include "../include/json.h"
#include "json_limits_unit_tests.h"

/**
 * Room for the name of a check: its text, and a JSON text or two.
 */
#define NAME_SIZE 512

/**
 * The room for a text that is put together from its parts.
 */
#define JOINED_TEXT_SIZE 128

/**
 * The first and the last character that a reader can see: '!' and '~'. Beside a
 * number, some of them belong to the number.
 */
#define FIRST_VISIBLE_CHARACTER 33
#define LAST_VISIBLE_CHARACTER 126

/**
 * The levels of a tree that no call per level could free on a usual stack.
 */
#define VERY_DEEP_LEVELS 1000000

/**
 * The levels of a text that no call per level could read on a usual stack.
 */
#define VERY_DEEP_TEXT_LEVELS 10000000

/**
 * A JSON text in its parts: a space may stand before, between and after them.
 */
struct divided_text {
  /**
   * The parts, in the order of the text.
   *
   * @var const char *const *parts.
   */
  const char *const *parts;

  /**
   * The number of parts.
   *
   * @var size_t part_count.
   */
  size_t part_count;

  /**
   * The text without any space, as json_encode() writes it.
   *
   * @var const char *compact_text.
   */
  const char *compact_text;

  /**
   * 1 when a part is a number, otherwise 0. A visible character isn't tested
   * then: a digit beside the number gives another number.
   *
   * @var int has_numbers.
   */
  int has_numbers;
};

/**
 * Tells whether a byte may stand between two parts of a JSON text (RFC 8259,
 * section 2).
 *
 * @param int byte
 *   The byte, from 1 to 255.
 *
 * @return int
 *   1 for a space, a tab, an LF and a CR, otherwise 0.
 */
static int is_allowed_between_parts(int byte) {
  if (byte == ' ' || byte == '\t') {
    return 1;
  }
  return byte == '\n' || byte == '\r';
}

/**
 * Puts a text together, with one more byte before one of its parts.
 *
 * @param const struct divided_text *divided
 *   The text in its parts.
 * @param size_t place
 *   The part that the byte stands before; the number of parts for the end.
 * @param int byte
 *   The byte.
 * @param char *text
 *   Receives the text; it has room for JOINED_TEXT_SIZE characters.
 */
static void join_with_byte(const struct divided_text *divided, size_t place, int byte, char *text) {
  size_t length = 0;
  for (size_t i = 0; i <= divided->part_count; i++) {
    if (i == place) {
      text[length] = (char)(unsigned char)byte;
      length++;
    }
    if (i < divided->part_count) {
      size_t part_length = strlen(divided->parts[i]);
      memcpy(text + length, divided->parts[i], part_length);
      length += part_length;
    }
  }
  text[length] = '\0';
}

/**
 * Checks one byte at one place of a text.
 *
 * @param const struct divided_text *divided
 *   The text in its parts.
 * @param size_t place
 *   The part that the byte stands before; the number of parts for the end.
 * @param int byte
 *   The byte.
 *
 * @return int
 *   0 when the byte is refused, or allowed and without an effect, as it must be;
 *   otherwise 1.
 */
static int check_byte_at_place(const struct divided_text *divided, size_t place, int byte) {
  char text[JOINED_TEXT_SIZE];
  join_with_byte(divided, place, byte, text);
  struct json *tree = json_decode(text);
  if (is_allowed_between_parts(byte) == 0) {
    if (tree == NULL) {
      return 0;
    }
    printf("  The byte %d before part %zu of %s was taken.\n", byte, place, divided->compact_text);
    json_destroy(tree);
    return 1;
  }

  // An allowed byte changes nothing: the tree is that of the text without it.
  char *encoded = json_encode(tree);
  json_destroy(tree);
  int is_same = (encoded != NULL && strcmp(encoded, divided->compact_text) == 0);
  allocator_free(encoded);
  if (is_same == 0) {
    printf("  The byte %d before part %zu of %s wasn't skipped.\n", byte, place, divided->compact_text);
    return 1;
  }
  return 0;
}

/**
 * Checks each byte from 1 to 255 at each place of a text where a space may stand.
 *
 * @param const struct divided_text *divided
 *   The text in its parts.
 *
 * @return int
 *   The number of failures.
 */
static int check_every_byte(const struct divided_text *divided) {
  int wrong_count = 0;
  int count = 0;
  for (size_t place = 0; place <= divided->part_count; place++) {
    for (int byte = 1; byte <= UCHAR_MAX; byte++) {
      int is_visible = (byte >= FIRST_VISIBLE_CHARACTER && byte <= LAST_VISIBLE_CHARACTER);
      if (is_visible == 1 && divided->has_numbers == 1) {
        continue;
      }
      wrong_count += check_byte_at_place(divided, place, byte);
      count++;
    }
  }
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "%d bytes between the parts of %s", count, divided->compact_text);
  return unit_test_report("json_decode()", wrong_count == 0, name);
}

/**
 * Checks what may stand between the parts of a text: only a space, a tab, an LF
 * and a CR.
 *
 * @return int
 *   The number of failures.
 */
static int check_bytes_between_parts(void) {
  const char *const word_parts[] = {"[", "true", ",", "{", "\"a\"", ":", "null", "}", ",", "\"b\"", "]"};
  const struct divided_text words = {word_parts, sizeof(word_parts) / sizeof(word_parts[0]), "[true,{\"a\":null},\"b\"]", 0};
  const char *const number_parts[] = {"{", "\"a\"", ":", "-1.5", ",", "\"b\"", ":", "[", "2", ",", "3", "]", "}"};
  const struct divided_text numbers = {number_parts, sizeof(number_parts) / sizeof(number_parts[0]), "{\"a\":-1.5,\"b\":[2,3]}", 1};
  return check_every_byte(&words) + check_every_byte(&numbers);
}

/**
 * Writes a text that is nested: an opening part again and again, a middle, and a
 * closing part as often.
 *
 * @param const char *opening
 *   The opening part.
 * @param const char *middle
 *   The middle.
 * @param const char *closing
 *   The closing part; "" for a text that never closes.
 * @param size_t count
 *   How often the opening and the closing part stand there.
 *
 * @return char*
 *   The text, which the caller frees, or NULL when the memory is missing.
 */
static char *nested_text(const char *opening, const char *middle, const char *closing, size_t count) {
  size_t opening_length = strlen(opening);
  size_t middle_length = strlen(middle);
  size_t closing_length = strlen(closing);
  char *text = allocator_allocate((opening_length + closing_length) * count + middle_length + 1, sizeof(char));
  if (text == NULL) {
    return NULL;
  }
  char *end = text;
  for (size_t i = 0; i < count; i++) {
    memcpy(end, opening, opening_length);
    end += opening_length;
  }
  memcpy(end, middle, middle_length);
  end += middle_length;
  for (size_t i = 0; i < count; i++) {
    memcpy(end, closing, closing_length);
    end += closing_length;
  }
  *end = '\0';
  return text;
}

/**
 * Checks a nested text at the limit, or one level past it.
 *
 * @param const char *opening
 *   The opening part of each step.
 * @param const char *middle
 *   What stands in the middle.
 * @param const char *closing
 *   The closing part of each step.
 * @param size_t count
 *   The number of steps.
 * @param int is_accepted
 *   1 when the text must be read and written again, 0 when it must be refused.
 *
 * @return int
 *   The number of failures.
 */
static int check_nested_text(const char *opening, const char *middle, const char *closing, size_t count, int is_accepted) {
  char *text = nested_text(opening, middle, closing, count);
  if (text == NULL) {
    return unit_test_report("allocator_allocate()", 0, "there is no memory for the nested text");
  }
  struct json *tree = json_decode(text);
  int is_right = (tree == NULL);
  if (is_accepted == 1) {
    // What was read is written again, letter for letter.
    char *encoded = json_encode(tree);
    is_right = (encoded != NULL && strcmp(encoded, text) == 0);
    allocator_free(encoded);
  }
  json_destroy(tree);
  allocator_free(text);
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "%zu times '%s' around '%s' is %s", count, opening, middle, (is_accepted == 1) ? "read and written" : "refused");
  return unit_test_report("json_decode()", is_right, name);
}

/**
 * Checks the depth of texts: JSON_MAX_DEPTH levels are read and written, and one
 * more is refused, for arrays, for objects and for both mixed.
 *
 * @return int
 *   The number of failures.
 */
static int check_depth_of_texts(void) {
  const size_t limit = JSON_MAX_DEPTH;
  int failures = check_nested_text("[", "1", "]", limit, 1);
  failures += check_nested_text("[", "1", "]", limit + 1, 0);
  failures += check_nested_text("{\"a\":", "1", "}", limit, 1);
  failures += check_nested_text("{\"a\":", "1", "}", limit + 1, 0);

  // An empty array and an empty object are a level too.
  failures += check_nested_text("[", "[]", "]", limit - 1, 1);
  failures += check_nested_text("[", "[]", "]", limit, 0);
  failures += check_nested_text("{\"a\":", "{}", "}", limit - 1, 1);
  failures += check_nested_text("{\"a\":", "{}", "}", limit, 0);

  // Both mixed: each step has two levels.
  failures += check_nested_text("[{\"a\":", "1", "}]", limit / 2, 1);
  failures += check_nested_text("[{\"a\":", "[1]", "}]", limit / 2, 0);

  // Two branches side by side: the levels of the first don't count for the second.
  failures += check_nested_text("[[[[1]]],", "1", "]", limit - 3, 1);
  return failures;
}

/**
 * Checks a text of ten million opening brackets: it is refused, and doesn't use
 * up the stack.
 *
 * @return int
 *   The number of failures.
 */
static int check_very_deep_text(void) {
  return check_nested_text("[", "", "", VERY_DEEP_TEXT_LEVELS, 0);
}

/**
 * Builds a tree of arrays or of objects that lie inside each other.
 *
 * @param int is_object
 *   1 for objects with one member each, 0 for arrays.
 * @param size_t levels
 *   The number of levels, at least 1; the innermost one is empty.
 *
 * @return struct json*
 *   The tree, or NULL when the memory is missing.
 */
static struct json *build_nested_tree(int is_object, size_t levels) {
  struct json *inner = (is_object == 1) ? json_empty_object() : json_array();
  for (size_t i = 1; i < levels && inner != NULL; i++) {
    struct json *outer = (is_object == 1) ? json_object("a", inner) : json_array();
    if (outer == NULL) {
      json_destroy(inner);
      return NULL;
    }
    if (is_object == 0 && json_push(outer, inner) != 0) {
      json_destroy(inner);
      json_destroy(outer);
      return NULL;
    }
    inner = outer;
  }
  return inner;
}

/**
 * Checks that json_encode() takes a tree of JSON_MAX_DEPTH levels and refuses one
 * level more.
 *
 * @return int
 *   The number of failures.
 */
static int check_depth_of_trees(void) {
  int failures = 0;
  for (int is_object = 0; is_object <= 1; is_object++) {
    struct json *deepest = build_nested_tree(is_object, JSON_MAX_DEPTH);
    struct json *too_deep = build_nested_tree(is_object, JSON_MAX_DEPTH + 1);
    char *deepest_text = json_encode(deepest);
    char *too_deep_text = json_encode(too_deep);
    const char *kind = (is_object == 1) ? "objects" : "arrays";
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "%d levels of %s are written", JSON_MAX_DEPTH, kind);
    failures += unit_test_report("json_encode()", deepest_text != NULL, name);
    snprintf(name, sizeof(name), "one more level of %s is refused", kind);
    failures += unit_test_report("json_encode()", too_deep != NULL && too_deep_text == NULL, name);
    allocator_free(deepest_text);
    allocator_free(too_deep_text);
    json_destroy(deepest);
    json_destroy(too_deep);
  }
  return failures;
}

/**
 * Checks that json_destroy() frees a tree of a million levels, and doesn't use up
 * the stack.
 *
 * The check passes when the calls come back; the sanitizers and Valgrind see a
 * block that is left.
 *
 * @return int
 *   The number of failures.
 */
static int check_very_deep_trees(void) {
  int failures = 0;
  for (int is_object = 0; is_object <= 1; is_object++) {
    struct json *tree = build_nested_tree(is_object, VERY_DEEP_LEVELS);
    const int is_built = (tree != NULL);
    json_destroy(tree);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "it frees %d levels of %s", VERY_DEEP_LEVELS, (is_object == 1) ? "objects" : "arrays");
    failures += unit_test_report("json_destroy()", is_built, name);
  }
  return failures;
}

/** {@inheritdoc} */
int run_json_limits_unit_tests(void) {
  int failures = check_bytes_between_parts();
  failures += check_depth_of_texts();
  failures += check_very_deep_text();
  failures += check_depth_of_trees();
  failures += check_very_deep_trees();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
