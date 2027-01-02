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

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <str_buffer.h>
#include <test.h>
#include "tree_checks.h"

/** {@inheritdoc} */
size_t check_tree_text(const char *name, const struct json *tree, const char *expected) {
  char *text = json_encode(tree, NULL);
  size_t failure_count = unit_test_text(name, text, expected);
  allocator_free(text);
  return failure_count;
}

/** {@inheritdoc} */
size_t check_document(const char *name, const char *document, const char *expected) {
  struct json *tree = json_decode(document, NULL);
  size_t failure_count = check_tree_text(name, tree, expected);
  json_destroy(&tree);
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

/**
 * Write the children of a container, each as json_encode() writes it, with its name in front.
 *
 * @param const struct json *container
 *   The array or the object.
 *
 * @return char*
 *   The text, such as "1,[2]" or "a:1,b:2", which the caller frees with allocator_free(). NULL
 *   when a child has no text, or there is not enough memory.
 */
static char* write_children(const struct json *container) {
  struct str_buffer *buffer = str_buffer_create(0);
  const struct json *child = json_first_child(container);
  while (child != NULL) {
    const char *name = json_name(child);
    if (name != NULL) {
      str_buffer_append(buffer, name);
      str_buffer_append(buffer, ":");
    }
    char *text = json_encode(child, NULL);
    str_buffer_append(buffer, text);
    allocator_free(text);
    child = json_next(child);
    str_buffer_append(buffer, (child != NULL) ? "," : "");
  }
  return str_buffer_finish(&buffer);
}

/** {@inheritdoc} */
size_t check_remembered_refusal(const char *name, const struct json *container, enum json_status status, const char *expected_children) {
  struct json_error error = {.status = JSON_OK};
  char *text = json_encode(container, &error);
  size_t failure_count = unit_test_report(name, "it is remembered, so there is no text", text == NULL && error.status == status);
  allocator_free(text);
  char *children = write_children(container);
  failure_count += unit_test_text(name, children, expected_children);
  allocator_free(children);
  return failure_count;
}

/** {@inheritdoc} */
bool is_same_after_reading(const struct json *tree) {
  char *text = json_encode(tree, NULL);
  struct json *second_tree = json_decode(text, NULL);
  char *second_text = json_encode(second_tree, NULL);
  json_destroy(&second_tree);
  bool is_same = false;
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
    if (type == JSON_ARRAY) {
      json_array_add(outer, tree);
    } else {
      json_object_add(outer, "a", tree);
    }
    tree = outer;
  }
  return tree;
}

/** {@inheritdoc} */
char* join_texts(const char *first, const char *second, const char *third) {
  struct str_buffer *buffer = str_buffer_create(0);
  str_buffer_append(buffer, first);
  str_buffer_append(buffer, second);
  str_buffer_append(buffer, third);
  char *text = str_buffer_finish(&buffer);
  return text;
}
