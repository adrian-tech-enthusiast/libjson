#ifndef PRINT_H
#define PRINT_H

#include "../include/json.h"

/**
 * Prints a JSON string.
 *
 * @param const char *json_string
 *   The json string to print.
 */
void json_string_print(const char *json_string);

/**
 * Prints a JSON object.
 *
 * @param struct json *object
 *   The JSON object to print.
 */
void json_object_print(struct json *object);

#endif // PRINT_H
