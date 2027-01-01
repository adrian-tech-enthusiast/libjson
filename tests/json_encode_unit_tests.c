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
 * @file json_encode_unit_tests.c
 * @brief The tests of json_encode().
 */

#include <float.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <allocator.h>
#include <test.h>
#include "json_encode_unit_tests.h"
#include "tree_checks.h"

/**
 * Check that the tree of a text gives the same text again, wherever something empty stands.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_documents(void) {
  const char *const documents[] = {
    "{}", "[]", "null", "true", "false", "\"\"",
    "[{},1]", "[{},{}]", "[[],[]]", "[{},\"x\",3]", "[1,{\"x\":\"a\"},{}]",
    "{\"a\":{}}", "{\"a\":[]}", "{\"a\":[{},1]}", "{\"a\":null,\"b\":[true,false]}", "{\"\":{\"\":\"\"}}",
    "{\"employee\":{\"name\":\"John\",\"age\":30,\"city\":\"New York\"}}",
    "[[1,2,3,4],[5,6,7,8]]",
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(documents) / sizeof(documents[0]); i++) {
    struct json *tree = json_decode(documents[i], NULL);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "json_encode() of %s", documents[i]);
    failure_count += check_tree_text(name, tree, documents[i]);
    json_destroy(&tree);
  }
  return failure_count;
}

/**
 * Check the texts of numbers: as a person types them, and up to 17 digits where they are needed.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_numbers(void) {
  const double numbers[] = {0.0, -0.0, 30.0, 2.5, 0.1, 3.14, 1e-7, 123456789.125, 1.0 / 3.0, 0.1 + 0.2, 100000.0, 9007199254740992.0, 42417000000000000.0, -2.5e17, DBL_TRUE_MIN, DBL_MAX};
  const char *const texts[] = {"0", "-0", "30", "2.5", "0.1", "3.14", "1e-07", "123456789.125", "0.3333333333333333", "0.30000000000000004", "100000", "9007199254740992", "4.2417e+16", "-2.5e+17", "5e-324", "1.7976931348623157e+308"};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(numbers) / sizeof(numbers[0]); i++) {
    struct json *node = json_number(numbers[i]);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "the number %s", texts[i]);
    failure_count += check_tree_text(name, node, texts[i]);
    json_destroy(&node);
  }
  return failure_count;
}

/**
 * Check that json_decode() reads the same number again, bit for bit.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_same_numbers(void) {
  const double numbers[] = {0.1, 1.0 / 3.0, 1e-300, -2.5e17, 123456789.123456789, -0.0, DBL_MAX, DBL_MIN, 4.9406564584124654e-324};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(numbers) / sizeof(numbers[0]); i++) {
    struct json *node = json_number(numbers[i]);
    char *text = json_encode(node, NULL);
    struct json *decoded = json_decode(text, NULL);
    double number = 99.0;
    enum json_status status = json_node_to_double(decoded, &number);
    bool is_same = unit_test_is_same_number(number, numbers[i]);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "the number %.17g", numbers[i]);
    failure_count += unit_test_report(name, "it is the same after its text was read", status == JSON_OK && is_same);
    allocator_free(text);
    json_destroy(&decoded);
    json_destroy(&node);
  }
  return failure_count;
}

/**
 * Check the text of a node inside a tree: it has what is in the node, and not its name.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_inner_nodes(void) {
  struct json *tree = json_decode("{\"a\":{\"b\":[1,2],\"c\":3},\"d\":4}", NULL);
  const struct json *node = json_find(tree, "a");
  size_t failure_count = check_tree_text("json_encode() of an object inside a tree", node, "{\"b\":[1,2],\"c\":3}");
  node = json_find_path(tree, "a.b", '.');
  failure_count += check_tree_text("json_encode() of an array inside a tree", node, "[1,2]");
  node = json_find_element(node, 0);
  failure_count += check_tree_text("json_encode() of a number inside a tree", node, "1");
  json_destroy(&tree);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_json_encode_unit_tests(void) {
  size_t failure_count = check_documents();
  failure_count += check_numbers();
  failure_count += check_same_numbers();
  failure_count += check_inner_nodes();
  failure_count += check_tree_text("json_encode() of NULL", NULL, NULL);
  return failure_count;
}
