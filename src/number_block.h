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
 * @file number_block.h
 * @brief The node that holds a whole array of numbers.
 */

#ifndef NUMBER_BLOCK_H
#define NUMBER_BLOCK_H

#include <stddef.h>
#include "node.h"

/**
 * A node of JSON_NUMBERS, with its numbers.
 *
 * It begins with the node, so both have the same address, and a node of this type leads to its
 * numbers. They have no field in struct json, because every node of a tree would be larger then.
 */
struct number_block {

  /**
   * What each node has. Its type is JSON_NUMBERS.
   *
   * @var struct json node.
   */
  struct json node;

  /**
   * The numbers, in a block of their own. NULL when there are none.
   *
   * @var double *numbers.
   */
  double *numbers;

  /**
   * How many there are.
   *
   * @var size_t count.
   */
  size_t count;
};

/**
 * Create a node of JSON_NUMBERS with room for its numbers, which the caller writes.
 *
 * @param size_t count
 *   How many numbers it has. With 0, there is no room, and .numbers is NULL.
 *
 * @return struct number_block*
 *   The node, which json_destroy() frees. NULL when there is not enough memory.
 */
struct number_block* json_internal_create_block(size_t count);

/**
 * Count the numbers of a node.
 *
 * @param const struct json *node
 *   The node, whose type is JSON_NUMBERS.
 *
 * @return size_t
 *   How many there are.
 */
size_t json_internal_count_numbers(const struct json *node);

/**
 * Free the numbers of a node, and not the node.
 *
 * @param struct json *node
 *   The node, whose type is JSON_NUMBERS, and which is freed next.
 */
void json_internal_free_numbers(struct json *node);

#endif // NUMBER_BLOCK_H
