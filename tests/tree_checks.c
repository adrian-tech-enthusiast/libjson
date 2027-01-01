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
 * @file tree_checks.c
 * @brief What several test files check about a tree, and the trees that they build.
 */

#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <strutils.h>
#include <test.h>
#include "tree_checks.h"

/** {@inheritdoc} */
size_t check_tree_text(const char *name, const struct json *tree, const char *expected) {
  char *text = json_encode(tree);
  size_t failure_count = unit_test_text(name, text, expected);
  allocator_free(text);
  return failure_count;
}

/** {@inheritdoc} */
size_t check_document(const char *name, const char *document, const char *expected) {
  struct json *tree = json_decode(document);
  size_t failure_count = check_tree_text(name, tree, expected);
  json_destroy(tree);
  return failure_count;
}

/** {@inheritdoc} */
size_t check_refused_documents(const char *subject, const char *const *documents, size_t document_count) {
  size_t failure_count = 0;
  for (size_t i = 0; i < document_count; i++) {
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "%s: %s", subject, documents[i]);
    failure_count += check_document(name, documents[i], NULL);
  }
  return failure_count;
}

/** {@inheritdoc} */
int is_same_after_reading(const struct json *tree) {
  char *text = json_encode(tree);
  struct json *second_tree = json_decode(text);
  char *second_text = json_encode(second_tree);
  json_destroy(second_tree);
  int is_same = 0;
  if (text != NULL && second_text != NULL) {
    is_same = (strcmp(text, second_text) == 0);
  }
  allocator_free(text);
  allocator_free(second_text);
  return is_same;
}

/** {@inheritdoc} */
struct json* build_nested_tree(enum json_type type, size_t level_count) {
  struct json *tree = (type == JSON_ARRAY) ? json_array() : json_object();
  for (size_t i = 1; i < level_count; i++) {
    struct json *outer = (type == JSON_ARRAY) ? json_array() : json_object();
    int status = (type == JSON_ARRAY) ? json_array_add(outer, tree) : json_object_add(outer, "a", tree);
    if (status != 0) {
      json_destroy(outer);
      return NULL;
    }
    tree = outer;
  }
  return tree;
}

/** {@inheritdoc} */
char* join_texts(const char *first, const char *second, const char *third) {
  struct st_buffer *buffer = st_buffer_create(0);

  // The buffer remembers when it refuses one, and then it gives no text.
  (void)st_buffer_append(buffer, first);
  (void)st_buffer_append(buffer, second);
  (void)st_buffer_append(buffer, third);
  char *text = st_buffer_take_text(buffer);
  st_buffer_destroy(buffer);
  return text;
}
