#ifndef PRINT_H
#define PRINT_H

#include "../include/json.h"

/**
 * Prints a JSON object as one line, without spaces between its values.
 *
 * @param struct json *object
 *   The JSON object to print.
 */
void json_object_print(struct json *object);

#endif // PRINT_H
