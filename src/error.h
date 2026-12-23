#ifndef ERROR_H
#define ERROR_H

#include <stddef.h>
#include "../include/json.h"

/**
 * Writes down why a text or a file was refused, and where.
 *
 * @param struct json_error *error
 *   Receives the reason; NULL when the caller doesn't want it.
 * @param const char *reason
 *   The reason, without its place.
 * @param size_t line
 *   The line, from 1, or 0 when the reason has no place.
 * @param size_t column
 *   The byte in that line, from 1, or 0 when the reason has no place.
 */
void json_set_error(struct json_error *error, const char *reason, size_t line, size_t column);

#endif // ERROR_H
