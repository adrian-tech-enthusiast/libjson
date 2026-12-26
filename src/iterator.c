#include <errno.h>
#include <float.h>
#include <limits.h>
#include <math.h>
#include <string.h>
#include <allocator.h>
#include <strutils.h>
#include "../include/json.h"

/**
 * What this file assumes about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(INT_MAX == 2147483647, "libjson needs an int of 32 bits: a double must hold the numbers beside its limits exactly");
_Static_assert(DBL_MANT_DIG == 53 && DBL_MAX_EXP == 1024, "libjson needs the usual double of 64 bits (IEEE 754): it is what the numbers of a text become");

/**
 * Check whether a node's key equals a path segment.
 *
 * A node without a key (an array, one of its elements, an empty object)
 * never equals a segment. A key equals a segment only when it has the
 * segment's length and characters.
 *
 * @param const char *key
 *   The node's key, or NULL when the node has no key.
 * @param const char *segment
 *   The first character of the path segment.
 * @param size_t segment_length
 *   The length of the path segment.
 *
 * @return int
 *   1 when the key equals the segment, otherwise 0.
 */
static int key_matches_segment(const char *key, const char *segment, size_t segment_length) {
  // A node without a key never matches a path segment.
  if (key == NULL) {
    return 0;
  }
  // The key must have the segment's length.
  if (strlen(key) != segment_length) {
    return 0;
  }
  // The key must have the segment's characters.
  return strncmp(key, segment, segment_length) == 0;
}

/** {@inheritdoc} */
struct json *json_find_node(struct json *object, const char *path, const char delimiter) {
  // Check the incoming pointers; a NULL object or path finds nothing.
  if (object == NULL || path == NULL) {
    return NULL;
  }
  // Build the delimiter as a two-character string; strcspn takes a
  // '\0'-terminated string of delimiters.
  char delimiter_string[] = {delimiter, '\0'};
  // Set the node being searched.
  struct json *node = object;
  // Set the cursor to the start of the path.
  const char *cursor = path;
  // Remember whether any segment matched a key, so that a path with no
  // segments returns NULL, as strtok's version did.
  int matched_any_segment = 0;
  // Walk the path one segment at a time, without copying or writing it.
  while (*cursor != '\0') {
    // Measure the segment that starts at the cursor.
    size_t segment_length = strcspn(cursor, delimiter_string);
    const char *segment = cursor;
    // Move the cursor past the segment and past the delimiter that follows it.
    cursor = cursor + segment_length;
    if (*cursor != '\0') {
      cursor = cursor + 1;
    }
    // Skip empty segments, as strtok skipped them.
    if (segment_length == 0) {
      continue;
    }
    // An object built with json_empty_object() and json_push(), and an
    // object element of a decoded array, is one node without a key whose
    // value is the chain of its members, the form the encoder already reads.
    // Search the members instead, so a built object behaves like a decoded
    // one; an empty object has no members, so its value is NULL and the
    // search below finds nothing.
    if (node->key == NULL && node->type == JSON_OBJECT) {
      node = (struct json *)node->value;
    }
    // Find the sibling whose key equals the segment. A node without a key
    // never matches, so the search moves on to its next sibling.
    while (node != NULL && key_matches_segment(node->key, segment, segment_length) == 0) {
      node = node->next;
    }
    // Check if the segment was found.
    if (node == NULL) {
      // The given path does not exist in the JSON object.
      return NULL;
    }
    // Set the node to its value; the path descends into the value.
    node = (struct json *)node->value;
    if (node == NULL) {
      return NULL;
    }
    // Remember that a segment matched.
    matched_any_segment = 1;
  }
  // A path with no segments finds nothing, as strtok's version did.
  if (matched_any_segment == 0) {
    return NULL;
  }
  // Return the target node.
  return node;
}

/** {@inheritdoc} */
struct json *json_find_node_by_index(struct json *object, const int index) {
  // Check the incoming pointer; a NULL object finds nothing.
  if (object == NULL) {
    return NULL;
  }
  // An array's element is reached by its position: walk the elements,
  // counting from 0, and return the one at the index.
  if (object->type == JSON_ARRAY) {
    // A negative index finds nothing.
    if (index < 0) {
      return NULL;
    }
    // Set the element being checked to the array's first element.
    struct json *element = (struct json *)object->value;
    // Set the position of the element being checked, counting from 0.
    int position = 0;
    // Walk the elements up to the given index; an index past the last
    // element ends the walk on NULL.
    while (element != NULL && position < index) {
      element = element->next;
      position = position + 1;
    }
    // Return the element at the index, or NULL when the array is empty or
    // the index is past its last element.
    return element;
  }
  // JSON requires all the keys to be strings, so on any other node the index
  // is turned into a string and looked up as a key.
  char *path = st_itos(index);
  if (path == NULL) {
    return NULL;
  }
  // Find the node.
  struct json *node = json_find_node(object, path, '.');
  // Free the memory.
  allocator_free(path);
  // Return the JSON node.
  return node;
}

/** {@inheritdoc} */
size_t json_count(const struct json *container) {
  if (container == NULL || (container->type != JSON_ARRAY && container->type != JSON_OBJECT)) {
    return 0;
  }
  // An object with a key is its own first entry. An array, and an object without
  // a key, hold their nodes in the value.
  const struct json *current = container;
  if (container->key == NULL) {
    current = container->value;
  }
  size_t count = 0;
  while (current != NULL) {
    count++;
    current = current->next;
  }
  return count;
}

/**
 * Converts a number to an int without its decimals, or refuses it.
 *
 * @param const double number
 *   The number.
 * @param int *value_out
 *   Receives the int, on success only.
 *
 * @return int
 *   0 on success. 1 when no int holds the number, or it is NaN.
 */
static int convert_to_int(const double number, int *value_out) {
  // C leaves open what a cast gives outside of these limits. NaN is on neither
  // side of a limit, so it is refused too.
  const int is_inside = (number > (double)INT_MIN - 1.0 && number < (double)INT_MAX + 1.0);
  if (is_inside == 0) {
    return 1;
  }
  *value_out = (int)number;
  return 0;
}

/** {@inheritdoc} */
double json_value_to_double(const void *value) {
  if (value == NULL) {
    return NAN;
  }
  return *(const double *)value;
}

/** {@inheritdoc} */
int json_number_value_to_int(const void *value) {
  const double number = json_value_to_double(value);
  // The result stays 0 when no int holds the number.
  int result = 0;
  (void)convert_to_int(number, &result);
  return result;
}

/** {@inheritdoc} */
long double json_number_string_value_to_long_double(const void *value) {
  if (value == NULL) {
    errno = EINVAL;
    return 0;
  }
  return st_stold(value);
}

/** {@inheritdoc} */
int json_node_to_double(const struct json *node, double *value_out) {
  if (node == NULL || value_out == NULL) {
    return 1;
  }
  if (node->type != JSON_NUMBER || node->value == NULL) {
    return 1;
  }
  *value_out = *(const double *)node->value;
  return 0;
}

/** {@inheritdoc} */
int json_node_to_int(const struct json *node, int *value_out) {
  double number = 0.0;
  if (value_out == NULL || json_node_to_double(node, &number) != 0) {
    return 1;
  }
  return convert_to_int(number, value_out);
}

/** {@inheritdoc} */
int json_node_to_long_double(const struct json *node, long double *value_out) {
  if (node == NULL || value_out == NULL) {
    return 1;
  }
  if (node->type != JSON_STRING || node->value == NULL) {
    return 1;
  }
  // st_stold() says only with errno whether the string is a number.
  errno = 0;
  const long double number = st_stold(node->value);
  if (errno != 0) {
    return 1;
  }
  *value_out = number;
  return 0;
}

/** {@inheritdoc} */
struct json *json_get_array(struct json *json_object, const char *path) {
  struct json *node = json_find_node(json_object, path, '.');
  if (node == NULL || node->value == NULL || node->type != JSON_ARRAY) {
    return NULL;
  }
  return node;
}

/** {@inheritdoc} */
struct json *json_get_object(struct json *json_object, const char *path) {
  struct json *node = json_find_node(json_object, path, '.');
  if (node == NULL || node->value == NULL || node->type != JSON_OBJECT) {
    return NULL;
  }
  return node;
}

/** {@inheritdoc} */
void *json_get_number(struct json *json_object, const char *path) {
  struct json *node = json_find_node(json_object, path, '.');
  if (node == NULL || node->value == NULL || node->type != JSON_NUMBER) {
    return NULL;
  }
  return node->value;
}

/** {@inheritdoc} */
void *json_get_number_string(struct json *json_object, const char *path) {
  struct json *node = json_find_node(json_object, path, '.');
  if (node == NULL || node->value == NULL || node->type != JSON_STRING) {
    return NULL;
  }
  return node->value;
}
