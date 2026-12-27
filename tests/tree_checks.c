/**
 * @file tree_checks.c
 * @brief What several test files check about a tree.
 */

#include <allocator.h>
#include <test.h>
#include "tree_checks.h"

/** {@inheritdoc} */
int check_tree_text(const char *name, const struct json *tree, const char *expected) {
  char *text = json_encode(tree);
  int failure_count = unit_test_text(name, text, expected);
  allocator_free(text);
  return failure_count;
}

/** {@inheritdoc} */
struct json *build_nested_arrays(size_t level_count) {
  struct json *tree = json_array();
  for (size_t i = 1; i < level_count; i++) {
    struct json *outer = json_array();
    if (json_array_add(outer, tree) != 0) {
      json_destroy(outer);
      return NULL;
    }
    tree = outer;
  }
  return tree;
}
