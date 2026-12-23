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

/**
 * Says whether a child needs an object of its own in its container.
 *
 * The members of an object and the elements of an array are linked in the same
 * way. So a member that is an element itself would lead to the elements after it.
 *
 * @param const struct json *container
 *   The container.
 * @param const struct json *child
 *   The child.
 *
 * @return int
 *   1 for a member that goes into an array, otherwise 0.
 */
static int needs_object(const struct json *container, const struct json *child) {
  return (container->type == JSON_ARRAY && child->key != NULL) ? 1 : 0;
}

/**
 * Creates the objects for the members among the items, or refuses the items.
 *
 * @param const struct json *container
 *   The array or the object that the items go into.
 * @param struct json **items
 *   The items.
 * @param int size
 *   The number of items.
 * @param struct json **objects_out
 *   Receives the empty objects, one for each member, linked through next. NULL
 *   when no item needs one.
 *
 * @return int
 *   0 on success. 1 when an item is NULL or the memory is missing; nothing is left
 *   then.
 */
static int create_objects(const struct json *container, struct json **items, int size, struct json **objects_out) {
  struct json *objects = NULL;
  for (int i = 0; i < size; ++i) {
    int is_refused = (items[i] == NULL);
    if (is_refused == 0 && needs_object(container, items[i]) == 1) {
      struct json *object = json_empty_object();
      if (object != NULL) {
        object->next = objects;
        objects = object;
      }
      is_refused = (object == NULL);
    }
    if (is_refused == 1) {
      json_destroy(objects);
      return 1;
    }
  }
  *objects_out = objects;
  return 0;
}

/**
 * Links a child to the end of its container.
 *
 * @param struct json *container
 *   The container, an array or an object.
 * @param struct json *child
 *   The child.
 */
static void link_child(struct json *container, struct json *child) {
  if (container->value == NULL) {
    container->value = child;
    container->last_child = child;
    return;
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
  last->next = child;
  child->prev = last;
  container->last_child = child;
}

/** {@inheritdoc} */
int json_push(struct json *container, struct json *child) {
  return json_push_multiple(container, &child, 1);
}

/** {@inheritdoc} */
int json_push_multiple(struct json *container, struct json **items, int size) {
  if (container == NULL || items == NULL) {
    return 1;
  }
  // Only these two types hold children, also when there are none to add.
  if (container->type != JSON_ARRAY && container->type != JSON_OBJECT) {
    return 1;
  }
  // Everything that can fail comes before the first change.
  struct json *objects = NULL;
  if (create_objects(container, items, size, &objects) != 0) {
    return 1;
  }
  for (int i = 0; i < size; ++i) {
    struct json *child = items[i];
    // A member takes the next object out of the list, and goes into it.
    struct json *object = (needs_object(container, child) == 1) ? objects : NULL;
    if (object != NULL) {
      objects = object->next;
      object->next = NULL;
      object->value = child;
      child = object;
    }
    link_child(container, child);
  }
  return 0;
}
