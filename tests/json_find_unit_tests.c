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
 * @file json_find_unit_tests.c
 * @brief The tests of the functions that find a node.
 */

#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <test.h>
#include "json_find_unit_tests.h"
#include "tree_checks.h"

/**
 * The document that most paths lead into.
 */
static const char document[] = "{\"name\":\"John\",\"a\":{\"b\":{\"c\":1},\"list\":[{\"k\":2}],\"none\":null},\"a.b\":3,\"\":{\"\":4,\"x\":5},\"nam\":6,\"\xc3\xa9\":7}";

/**
 * A path, and what it finds.
 */
struct path_case {

  /**
   * The path.
   *
   * @var const char *path.
   */
  const char *path;

  /**
   * The character between two names.
   *
   * @var char delimiter.
   */
  char delimiter;

  /**
   * The text of the value; NULL when there is none.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Check every path of a list in the document.
 *
 * @param const struct path_case *cases
 *   The paths.
 * @param size_t case_count
 *   Their number.
 *
 * @return int
 *   The number of failures.
 */
static int check_paths(const struct path_case *cases, size_t case_count) {
  struct json *tree = json_decode(document);
  int failure_count = 0;
  for (size_t i = 0; i < case_count; i++) {
    const struct json *found = json_find_node(tree, cases[i].path, cases[i].delimiter);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "json_find_node() of '%s' with the delimiter %d", cases[i].path, cases[i].delimiter);
    failure_count += check_tree_text(name, found, cases[i].expected);
  }
  json_destroy(tree);
  return failure_count;
}

/**
 * Check the paths that lead to a value.
 *
 * @return int
 *   The number of failures.
 */
static int check_found_paths(void) {
  const struct path_case cases[] = {
    {"name", '.', "\"John\""},
    {"nam", '.', "6"},
    {"\xc3\xa9", '.', "7"},
    {"a.b", '.', "{\"c\":1}"},
    {"a.b.c", '.', "1"},
    {"a/b/c", '/', "1"},
    {"a.b", '/', "3"},
    {"a.b", '\0', "3"},
    {"a.none", '.', "null"},
    {"a.list", '.', "[{\"k\":2}]"},
    {"", '.', "{\"\":4,\"x\":5}"},
    {".", '.', "4"},
    {".x", '.', "5"},
    {"", '\0', "{\"\":4,\"x\":5}"},
  };
  return check_paths(cases, sizeof(cases) / sizeof(cases[0]));
}

/**
 * Check the paths that lead nowhere.
 *
 * @return int
 *   The number of failures.
 */
static int check_missing_paths(void) {
  const struct path_case cases[] = {
    {"names", '.', NULL},
    {"na", '.', NULL},
    {"b", '.', NULL},
    {"a.c", '.', NULL},
    {"a..b", '.', NULL},
    {"a.b.", '.', NULL},
    {"..", '.', NULL},
    {"name.x", '.', NULL},
    {"nam.x", '.', NULL},
    {"a.none.x", '.', NULL},
    {"a.list.k", '.', NULL},
    {"a.list.0", '.', NULL},
    {"a.b.c", '/', NULL},
  };
  int failure_count = check_paths(cases, sizeof(cases) / sizeof(cases[0]));
  const struct json *found = json_find_node(NULL, "name", '.');
  failure_count += unit_test_report("json_find_node()", found == NULL, "there is nothing in NULL");
  struct json *tree = json_decode(document);
  found = json_find_node(tree, NULL, '.');
  failure_count += unit_test_report("json_find_node()", found == NULL, "no path finds nothing");
  const struct json *inner_object = json_find_node(tree, "a", '.');
  found = json_find_node(inner_object, "", '.');
  failure_count += unit_test_report("json_find_node()", inner_object != NULL && found == NULL, "an empty path finds nothing in an object without an empty name");
  json_destroy(tree);
  return failure_count;
}

/**
 * Check json_find_node_by_index() in an array, and in what is none.
 *
 * @return int
 *   The number of failures.
 */
static int check_indexes(void) {
  const char *const documents[] = {"[10,[20],30]", "[]", "{\"0\":1}", "\"text\"", "7"};
  const size_t indexes[] = {0, 1, 2, 3, SIZE_MAX};
  const char *const elements[] = {"10", "[20]", "30", NULL, NULL};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(documents) / sizeof(documents[0]); i++) {
    struct json *tree = json_decode(documents[i]);
    for (size_t j = 0; j < sizeof(indexes) / sizeof(indexes[0]); j++) {
      const struct json *found = json_find_node_by_index(tree, indexes[j]);
      char name[NAME_SIZE];
      (void)snprintf(name, sizeof(name), "json_find_node_by_index() of %zu in %s", indexes[j], documents[i]);
      failure_count += check_tree_text(name, found, (i == 0) ? elements[j] : NULL);
    }
    json_destroy(tree);
  }
  const struct json *found = json_find_node_by_index(NULL, 0);
  failure_count += unit_test_report("json_find_node_by_index()", found == NULL, "there is nothing in NULL");
  return failure_count;
}

/**
 * Check json_get_array() and json_get_object(), which look at the type too.
 *
 * @return int
 *   The number of failures.
 */
static int check_types(void) {
  const char *const paths[] = {"full.list", "full.object", "empty.list", "empty.object", "text", "none", "nothing"};
  const char *const arrays[] = {"[1,2]", NULL, "[]", NULL, NULL, NULL, NULL};
  const char *const objects[] = {NULL, "{\"a\":1,\"b\":2}", NULL, "{}", NULL, NULL, NULL};
  struct json *tree = json_decode("{\"full\":{\"list\":[1,2],\"object\":{\"a\":1,\"b\":2}},\"empty\":{\"list\":[],\"object\":{}},\"text\":\"[]\",\"none\":null}");
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(paths) / sizeof(paths[0]); i++) {
    char name[NAME_SIZE];
    const struct json *array = json_get_array(tree, paths[i]);
    (void)snprintf(name, sizeof(name), "json_get_array() of '%s'", paths[i]);
    failure_count += check_tree_text(name, array, arrays[i]);
    const struct json *object = json_get_object(tree, paths[i]);
    (void)snprintf(name, sizeof(name), "json_get_object() of '%s'", paths[i]);
    failure_count += check_tree_text(name, object, objects[i]);
  }
  json_destroy(tree);
  return failure_count;
}

/**
 * Check that a tree which a program built is searched like one that json_decode() made.
 *
 * @return int
 *   The number of failures.
 */
static int check_built_tree(void) {
  struct json *tree = json_object();
  struct json *employee = json_object();
  int failure_count = json_object_add(tree, "employee", employee);
  struct json *name = json_string("John");
  failure_count += json_object_add(employee, "name", name);
  const struct json *found = json_find_node(tree, "employee.name", '.');
  failure_count += unit_test_report("json_find_node()", found == name, "it finds the node that was added");
  found = json_find_node(employee, "name", '.');
  failure_count += unit_test_report("json_find_node()", found == name, "a path can begin at an inner object");
  found = json_get_object(tree, "employee");
  failure_count += unit_test_report("json_get_object()", found == employee, "it finds the object that was added");
  json_destroy(tree);
  return failure_count;
}

/** {@inheritdoc} */
int run_json_find_unit_tests(void) {
  int failure_count = check_found_paths();
  failure_count += check_missing_paths();
  failure_count += check_indexes();
  failure_count += check_types();
  failure_count += check_built_tree();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
