/**
 * @file tree_checks.h
 * @brief What several test files check about a tree.
 */

#ifndef TREE_CHECKS_H
#define TREE_CHECKS_H

#include "../include/json.h"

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
 * @return int
 *   0 when it is the same; otherwise 1.
 */
int check_tree_text(const char *name, const struct json *tree, const char *expected);

/**
 * Build arrays that lie inside each other, from the inner one to the outer one.
 *
 * @param size_t level_count
 *   Their number, from 1.
 *
 * @return struct json*
 *   The outer one, which json_destroy() frees. NULL when an array couldn't be added.
 */
struct json *build_nested_arrays(size_t level_count);

#endif // TREE_CHECKS_H
