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
 * @file number_block.c
 * @brief Create a node with a whole array of numbers, and give what it has.
 */

#include <stddef.h>
#include <string.h>
#include <allocator.h>
#include "number_block.h"

/**
 * Copy an array of numbers.
 *
 * @param const double *numbers
 *   The numbers.
 * @param size_t count
 *   How many there are, from 1.
 *
 * @return double*
 *   The copy, which the caller frees with allocator_free(). NULL when the memory is missing.
 */
static double* copy_numbers(const double *numbers, size_t count) {
  double *copy = allocator_allocate_double(count);
  if (copy != NULL) {
    memcpy(copy, numbers, count * sizeof(*copy));
  }
  return copy;
}

/** {@inheritdoc} */
struct json* json_numbers(const double *numbers, size_t count) {
  if (numbers == NULL && count > 0) {
    return NULL;
  }

  struct number_block *block = allocator_allocate_zeroed(1, sizeof(*block));
  if (block == NULL) {
    return NULL;
  }
  block->node.type = JSON_NUMBERS;
  block->count = count;
  if (count > 0) {
    block->numbers = copy_numbers(numbers, count);
    if (block->numbers == NULL) {
      allocator_free(block);
      return NULL;
    }
  }
  return (struct json *)block;
}

/** {@inheritdoc} */
const double* json_node_to_numbers(const struct json *node) {
  return (json_type(node) == JSON_NUMBERS) ? ((const struct number_block *)node)->numbers : NULL;
}

/** {@inheritdoc} */
size_t json_internal_count_numbers(const struct json *node) {
  return ((const struct number_block *)node)->count;
}

/** {@inheritdoc} */
void json_internal_free_numbers(struct json *node) {
  allocator_free(((struct number_block *)node)->numbers);
}
