// Calls the POSIX strdup function, which C11 does not declare.
#define _POSIX_C_SOURCE 200809L
#include <stdlib.h>
#include <string.h>
#include <strutils.h>
#include "../include/json.h"

/**
 * {@inheritdoc}
 */
struct json *json_string(const char *string) {
  // Duplicate the string value.
  char *value = strdup(string);
  if (value == NULL) {
    return NULL;
  }
  struct json *object = json_create(JSON_string, value);
  if (object == NULL) {
    free(value);
    return NULL;
  }
  return object;
}

/**
 * {@inheritdoc}
 */
struct json *json_number(const double number) {
  // Build the JSON double instance.
  size_t size = sizeof(double);
  double *value = (double *)malloc(size);
  if (value == NULL) {
    return NULL;
  }
  *value = number;
  struct json *object = json_create(JSON_number, value);
  if (object == NULL) {
    free(value);
    return NULL;
  }
  return object;
}

/**
 * {@inheritdoc}
 */
struct json *json_number_string(const double number) {
  // Convert the number to a string representation.
  char *value = ldtos(number);
  if (value == NULL) {
    return NULL;
  }
  // Create a JSON object with the string representation of the number.
  struct json *object = json_create(JSON_string, value);
  if (object == NULL) {
    free(value);
    return NULL;
  }
  return object;
}

/**
 * {@inheritdoc}
 */
struct json *json_bool(const int bool_value) {
  // Build the JSON boolean instance.
  int *value = (int *)malloc(sizeof(int));
  if (value == NULL) {
    return NULL;
  }
  *value = bool_value;
  struct json *object = json_create(JSON_boolean, value);
  if (object == NULL) {
    free(value);
    return NULL;
  }
  return object;
}

/**
 * {@inheritdoc}
 */
struct json *json_null(void) {
  return json_create(JSON_null, NULL);
}

/**
 * {@inheritdoc}
 */
struct json *json_array(void) {
  return json_create(JSON_array, NULL);
}

/**
 * {@inheritdoc}
 */
struct json *json_empty_object(void) {
  return json_create(JSON_object, NULL);
}

/**
 * {@inheritdoc}
 */
struct json *json_object(const char *key, void *value) {
  struct json *object = json_create(JSON_object, NULL);
  if (object == NULL) {
    return NULL;
  }
  char *object_key = strdup(key);
  if (object_key == NULL) {
    free(object);
    return NULL;
  }
  object->key = object_key;
  object->value = value;
  return object;
}

/**
 * {@inheritdoc}
 */
struct json *json_object_string(const char *key, const char *string) {
  // Build the JSON object.
  struct json *object = json_object(key, NULL);
  if (object == NULL) {
    return NULL;
  }
  // Add the JSON string value.
  object->value = json_string(string);
  if (object->value == NULL) {
    free(object->key);
    free(object);
    return NULL;
  }
  return object;
}

/**
 * {@inheritdoc}
 */
struct json *json_object_number(const char *key, const double number) {
  // Build the JSON object.
  struct json *object = json_object(key, NULL);
  if (object == NULL) {
    return NULL;
  }
  // Add the JSON number value.
  object->value = json_number(number);
  if (object->value == NULL) {
    free(object->key);
    free(object);
    return NULL;
  }
  return object;
}

/**
 * {@inheritdoc}
 */
struct json *json_object_number_string(const char *key, const double number) {
  // Convert the number to a string representation.
  char *value_string = ldtos(number);
  if (value_string == NULL) {
    return NULL;
  }
  // Create a JSON string object instance; it duplicates the string into the
  // node it builds, so the conversion is freed below whatever this call
  // returns.
  struct json *object = json_object_string(key, value_string);
  // Free the string the conversion allocated; the node holds its own copy.
  free(value_string);
  return object;
}

/**
 * {@inheritdoc}
 */
void json_push(struct json *container, struct json *child) {
  if (container->value == NULL) {
    container->value = child;
    return;
  }
  // Set iterator.
  struct json *iterator = (struct json *)container->value;
  // Add the child to the sibling list.
  while (iterator->next != NULL) {
    iterator = iterator->next;
  }
  // Add the child to the end of the sibling list.
  iterator->next = child;
  child->prev = iterator;
}

/**
 * {@inheritdoc}
 */
int json_push_multiple(struct json *container, struct json **items, int size) {
  if (container == NULL || items == NULL) {
    return 1;
  }
  for (int i = 0; i < size; ++i) {
    if (items[i] == NULL) {
      return 1;
    }
    json_push(container, items[i]);
  }
  return 0;
}
