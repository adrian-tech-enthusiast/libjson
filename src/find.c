/**
 * @file find.c
 * @brief Find a node in a tree, by its path or by its place.
 */

#include <string.h>
#include "node.h"

/**
 * One name in a path, such as "city" in "employee.city".
 */
struct path_name {

  /**
   * Its first character, in the path itself.
   *
   * @var const char *start.
   */
  const char *start;

  /**
   * The number of its characters. It can be 0.
   *
   * @var size_t length.
   */
  size_t length;
};

/**
 * Read the name at the start of a path.
 *
 * @param const char *path
 *   The path, or what is left of it.
 * @param char delimiter
 *   The character between two names.
 *
 * @return struct path_name
 *   The name.
 */
static struct path_name read_name(const char *path, char delimiter) {
  // strcspn() takes a text of delimiters.
  char delimiters[] = {delimiter, '\0'};
  struct path_name name = {.start = path, .length = strcspn(path, delimiters)};
  return name;
}

/**
 * Tell whether a key is this name.
 *
 * st_is_same_text() answers the same, but json_find_node() takes 31 ns with it for the third
 * name in the third one, and 25 ns with this function.
 *
 * @param const char *key
 *   The key.
 * @param const struct path_name *name
 *   The name.
 *
 * @return int
 *   1 when it is; otherwise 0.
 */
static int is_name(const char *key, const struct path_name *name) {
  return strncmp(key, name->start, name->length) == 0 && key[name->length] == '\0';
}

/**
 * Find the value of a member by its name.
 *
 * @param const struct json *object
 *   The object, or another node, which has no member.
 * @param const struct path_name *name
 *   The name.
 *
 * @return struct json*
 *   The value of the first member with this name; NULL when there is none.
 */
static struct json* find_member(const struct json *object, const struct path_name *name) {
  // The elements of an array have no keys.
  if (object->type != JSON_OBJECT) {
    return NULL;
  }

  struct json *member = object->first_child;
  while (member != NULL && !is_name(member->key, name)) {
    member = member->next;
  }
  return member;
}

/** {@inheritdoc} */
struct json* json_find_node(const struct json *node, const char *path, char delimiter) {
  if (node == NULL || path == NULL) {
    return NULL;
  }

  struct path_name name = read_name(path, delimiter);
  struct json *found = find_member(node, &name);

  // Another name follows when this one ends at a delimiter, and not at the end of the path.
  while (found != NULL && name.start[name.length] != '\0') {
    name = read_name(name.start + name.length + 1, delimiter);
    found = find_member(found, &name);
  }
  return found;
}

/** {@inheritdoc} */
struct json* json_find_node_by_index(const struct json *array, size_t index) {
  if (json_type(array) != JSON_ARRAY) {
    return NULL;
  }

  struct json *element = array->first_child;
  for (size_t i = 0; i < index && element != NULL; i++) {
    element = element->next;
  }
  return element;
}

/**
 * Find a node of one type by its path.
 *
 * @param const struct json *node
 *   The object where the path begins, or NULL.
 * @param const char *path
 *   The path, with points between its names.
 * @param enum json_type type
 *   The type.
 *
 * @return struct json*
 *   The node; NULL when there is none, or it has another type.
 */
static struct json* find_node_of_type(const struct json *node, const char *path, enum json_type type) {
  struct json *found = json_find_node(node, path, '.');
  return (json_type(found) == type) ? found : NULL;
}

/** {@inheritdoc} */
struct json* json_get_array(const struct json *node, const char *path) {
  return find_node_of_type(node, path, JSON_ARRAY);
}

/** {@inheritdoc} */
struct json* json_get_object(const struct json *node, const char *path) {
  return find_node_of_type(node, path, JSON_OBJECT);
}
