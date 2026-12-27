/**
 * @file encoder.h
 * @brief Write the nodes of a tree as JSON.
 */

#ifndef ENCODER_H
#define ENCODER_H

#include <strutils.h>
#include "../include/json.h"

/**
 * Append the text of a node, with everything in it.
 *
 * @param struct st_buffer *buffer
 *   The buffer. It remembers when the memory is missing.
 * @param const struct json *node
 *   The node.
 * @param size_t level
 *   The number of arrays and objects around the node: 0 for the text's own one.
 *
 * @return int
 *   0 on success. 1 when something lies deeper than JSON_MAX_DEPTH allows.
 */
int json_internal_encode_node(struct st_buffer *buffer, const struct json *node, size_t level);

#endif // ENCODER_H
