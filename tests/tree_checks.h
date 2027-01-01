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
 * @file tree_checks.h
 * @brief What several test files check about a tree, and the trees that they build.
 */

#ifndef TREE_CHECKS_H
#define TREE_CHECKS_H

#include <stdbool.h>
#include <stddef.h>
#include "../include/json.h"

/**
 * Room for the name of a check: a few words, and a short text.
 */
#define NAME_SIZE 160

/**
 * Check the text that json_encode() writes of a tree.
 *
 * @param const char *name
 *   What is checked, for the report.
 * @param const struct json *tree
 *   The tree, or NULL.
 * @param const char *expected
 *   The text; NULL when the tree is NULL or has to be refused.
 *
 * @return size_t
 *   0 when it is the same; otherwise 1.
 */
size_t check_tree_text(const char *name, const struct json *tree, const char *expected);

/**
 * Check the tree that json_decode() makes of a text, by the text that it gives again.
 *
 * @param const char *name
 *   What is checked, for the report.
 * @param const char *document
 *   The text.
 * @param const char *expected
 *   What json_encode() writes of the tree; NULL when the text has to be refused.
 *
 * @return size_t
 *   0 when it is right; otherwise 1.
 */
size_t check_document(const char *name, const char *document, const char *expected);

/**
 * Check that json_decode() refuses each text of a list.
 *
 * @param const char *subject
 *   What is wrong with all of them, for the report.
 * @param const char *const *documents
 *   The texts, which can be printed as they are.
 * @param size_t document_count
 *   Their number.
 *
 * @return size_t
 *   The number of texts that were accepted.
 */
size_t check_refused_documents(const char *subject, const char *const *documents, size_t document_count);

/**
 * Check an array or an object that could not take a child: it remembers why, and its other children
 * are as they were.
 *
 * @param const char *name
 *   What is checked, for the report.
 * @param const struct json *container
 *   The array or the object.
 * @param enum json_status status
 *   What json_encode() has to say about it.
 * @param const char *expected_children
 *   Its children, each as a text, with a comma between two of them: "1,[2]", or "a:1,b:2" with
 *   their names.
 *
 * @return size_t
 *   The number of failures.
 */
size_t check_remembered_refusal(const char *name, const struct json *container, enum json_status status, const char *expected_children);

/**
 * Tell whether a tree gives the same text again after its text was read.
 *
 * @param const struct json *tree
 *   The tree.
 *
 * @return bool
 *   True when it does. False when it doesn't, or when a text is refused.
 */
bool is_same_after_reading(const struct json *tree);

/**
 * Build arrays or objects that lie inside each other, from the inner one to the outer one.
 *
 * @param enum json_type type
 *   JSON_ARRAY, or JSON_OBJECT for objects with one member "a".
 * @param size_t level_count
 *   Their number, from 1.
 *
 * @return struct json*
 *   The outer one, which json_destroy() frees. NULL when the memory for it is missing.
 */
struct json* build_nested_tree(enum json_type type, size_t level_count);

/**
 * Write three texts behind each other.
 *
 * @param const char *first
 *   The first one.
 * @param const char *second
 *   The second one.
 * @param const char *third
 *   The third one.
 *
 * @return char*
 *   The whole text, which the caller frees with allocator_free(). NULL when the memory is
 *   missing.
 */
char* join_texts(const char *first, const char *second, const char *third);

#endif // TREE_CHECKS_H
