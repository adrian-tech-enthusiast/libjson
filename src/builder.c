#include <string.h>
#include <allocator.h>
#include <strutils.h>
#include "../include/json.h"

/** {@inheritdoc} */
struct json *json_string(const char *string) {
  // Duplicate the string value.
  char *value = st_copy_string(string);
  if (value == NULL) {
    return NULL;
  }
  struct json *object = json_create(JSON_STRING, value);
  if (object == NULL) {
    allocator_free(value);
    return NULL;
  }
  return object;
}

/** {@inheritdoc} */
struct json *json_number(const double number) {
  // Build the JSON double instance.
  double *value = allocator_allocate(1, sizeof(*value));
  if (value == NULL) {
    return NULL;
  }
  *value = number;
  struct json *object = json_create(JSON_NUMBER, value);
  if (object == NULL) {
    allocator_free(value);
    return NULL;
  }
  return object;
}

/** {@inheritdoc} */
struct json *json_number_string(const double number) {
  // Convert the number to a string representation.
  char *value = st_ldtos(number);
  if (value == NULL) {
    return NULL;
  }
  // Create a JSON object with the string representation of the number.
  struct json *object = json_create(JSON_STRING, value);
  if (object == NULL) {
    allocator_free(value);
    return NULL;
  }
  return object;
}

/** {@inheritdoc} */
struct json *json_bool(const int bool_value) {
  // Build the JSON boolean instance.
  int *value = allocator_allocate(1, sizeof(*value));
  if (value == NULL) {
    return NULL;
  }
  *value = bool_value;
  struct json *object = json_create(JSON_BOOLEAN, value);
  if (object == NULL) {
    allocator_free(value);
    return NULL;
  }
  return object;
}

/** {@inheritdoc} */
struct json *json_null(void) {
  return json_create(JSON_NULL, NULL);
}

/** {@inheritdoc} */
struct json *json_array(void) {
  return json_create(JSON_ARRAY, NULL);
}

/** {@inheritdoc} */
struct json *json_empty_object(void) {
  return json_create(JSON_OBJECT, NULL);
}

/** {@inheritdoc} */
struct json *json_object(const char *key, void *value) {
  struct json *object = json_create(JSON_OBJECT, NULL);
  if (object == NULL) {
    return NULL;
  }
  char *object_key = st_copy_string(key);
  if (object_key == NULL) {
    allocator_free(object);
    return NULL;
  }
  object->key = object_key;
  object->value = value;
  return object;
}

/** {@inheritdoc} */
struct json *json_object_string(const char *key, const char *string) {
  // Build the JSON object.
  struct json *object = json_object(key, NULL);
  if (object == NULL) {
    return NULL;
  }
  // Add the JSON string value.
  object->value = json_string(string);
  if (object->value == NULL) {
    allocator_free(object->key);
    allocator_free(object);
    return NULL;
  }
  return object;
}

/** {@inheritdoc} */
struct json *json_object_number(const char *key, const double number) {
  // Build the JSON object.
  struct json *object = json_object(key, NULL);
  if (object == NULL) {
    return NULL;
  }
  // Add the JSON number value.
  object->value = json_number(number);
  if (object->value == NULL) {
    allocator_free(object->key);
    allocator_free(object);
    return NULL;
  }
  return object;
}

/** {@inheritdoc} */
struct json *json_object_number_string(const char *key, const double number) {
  // Convert the number to a string representation.
  char *value_string = st_ldtos(number);
  if (value_string == NULL) {
    return NULL;
  }
  // Create a JSON string object instance; it duplicates the string into the
  // node it builds, so the conversion is freed below whatever this call
  // returns.
  struct json *object = json_object_string(key, value_string);
  // Free the string the conversion allocated; the node holds its own copy.
  allocator_free(value_string);
  return object;
}

/** {@inheritdoc} */
int json_push(struct json *container, struct json *child) {
  if (container == NULL || child == NULL) {
    return 1;
  }
  // The value of every other type is no list of nodes, or isn't there at all.
  if (container->type != JSON_ARRAY && container->type != JSON_OBJECT) {
    return 1;
  }
  if (container->value == NULL) {
    container->value = child;
    container->last_child = child;
    return 0;
  }
  // A container that json_decode() made doesn't know its last child yet.
  struct json *last = container->last_child;
  if (last == NULL) {
    last = (struct json *)container->value;
  }
  // The last child can have brought siblings of its own.
  while (last->next != NULL) {
    last = last->next;
  }
  // Add the child to the end of the sibling list.
  last->next = child;
  child->prev = last;
  container->last_child = child;
  return 0;
}

/** {@inheritdoc} */
int json_push_multiple(struct json *container, struct json **items, int size) {
  if (container == NULL || items == NULL) {
    return 1;
  }
  for (int i = 0; i < size; ++i) {
    if (json_push(container, items[i]) != 0) {
      return 1;
    }
  }
  return 0;
}
