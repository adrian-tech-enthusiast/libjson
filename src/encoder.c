/**
 * @file encoder.c
 * @brief Write each type of node as JSON.
 */

#include <errno.h>
#include <math.h>
#include "encoder.h"
#include "escape.h"
#include "node.h"

/**
 * Refuse a node that can't be written as JSON.
 *
 * @return int
 *   1, for the caller to return, with EINVAL in errno.
 */
static int refuse_node(void) {
  errno = EINVAL;
  return 1;
}

/**
 * Pass on the status of libstr, with its reason.
 *
 * libstr got everything that it needs, so only the memory can have been missing.
 *
 * @param int status
 *   What the function of libstr returned.
 *
 * @return int
 *   0 on success; otherwise 1, with ENOMEM in errno.
 */
static int check_memory(int status) {
  if (status != 0) {
    errno = ENOMEM;
    return 1;
  }
  return 0;
}

/**
 * Append a part of the text that needs no escapes.
 *
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 * @param const char *part
 *   The part.
 *
 * @return int
 *   0 on success; otherwise 1, with ENOMEM in errno.
 */
static int append_part(struct string_tokenizer *tokenizer, const char *part) {
  int status = st_append_string(tokenizer, part);
  return check_memory(status);
}

/**
 * Append a comma, when another node follows.
 *
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 * @param const struct json *node
 *   The element or the member that was written last.
 *
 * @return int
 *   0 on success, also without a comma; otherwise 1, with ENOMEM in errno.
 */
static int append_comma(struct string_tokenizer *tokenizer, const struct json *node) {
  if (node->next == NULL) {
    return 0;
  }
  return append_part(tokenizer, ",");
}

/**
 * Write a string, or a key.
 *
 * @param const char *value
 *   Its characters, or NULL.
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 *
 * @return int
 *   0 on success; otherwise 1, with the reason in errno.
 */
static int encode_string(const char *value, struct string_tokenizer *tokenizer) {
  if (value == NULL) {
    return refuse_node();
  }

  int status = json_write_string(tokenizer, value);
  return check_memory(status);
}

/**
 * Write a number.
 *
 * @param const double *value
 *   The value of the node, or NULL.
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 *
 * @return int
 *   0 on success; otherwise 1, with the reason in errno.
 */
static int encode_number(const double *value, struct string_tokenizer *tokenizer) {
  // JSON has no NaN or infinity (RFC 8259, section 6), and json_decode() couldn't read them.
  if (value == NULL || !isfinite(*value)) {
    return refuse_node();
  }

  int status = st_append_double(tokenizer, value);
  return check_memory(status);
}

/**
 * Write a boolean.
 *
 * @param const int *value
 *   The value of the node, or NULL.
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 *
 * @return int
 *   0 on success; otherwise 1, with the reason in errno.
 */
static int encode_boolean(const int *value, struct string_tokenizer *tokenizer) {
  if (value == NULL) {
    return refuse_node();
  }

  const char *word = (*value != 0) ? "true" : "false";
  return append_part(tokenizer, word);
}

/**
 * Write an array with its elements.
 *
 * @param const struct json *array
 *   The array. An empty one has no value, and becomes [].
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 * @param size_t level
 *   The number of arrays and objects around the elements, with this array.
 *
 * @return int
 *   0 on success; otherwise 1, with the reason in errno.
 */
static int encode_array(const struct json *array, struct string_tokenizer *tokenizer, size_t level) {
  if (append_part(tokenizer, "[") != 0) {
    return 1;
  }

  for (struct json *element = array->value; element != NULL; element = element->next) {
    if (json_encode_value(element, tokenizer, level) != 0 || append_comma(tokenizer, element) != 0) {
      return 1;
    }
  }
  return append_part(tokenizer, "]");
}

/**
 * Write one member of an object: its key, a colon and its value.
 *
 * @param const struct json *member
 *   The member.
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 * @param size_t level
 *   The number of arrays and objects around the value, with the member's object.
 *
 * @return int
 *   0 on success; otherwise 1, with the reason in errno.
 */
static int encode_member(const struct json *member, struct string_tokenizer *tokenizer, size_t level) {
  // Without a key or a value, the text would be {,"b":1}, which json_decode() refuses.
  if (member->key == NULL || member->value == NULL) {
    return refuse_node();
  }

  if (encode_string(member->key, tokenizer) != 0 || append_part(tokenizer, ":") != 0) {
    return 1;
  }
  return json_encode_value(member->value, tokenizer, level);
}

/**
 * Write an object with its members.
 *
 * @param const struct json *object
 *   The object, or its first member. An empty one has no member, and becomes {}.
 * @param struct string_tokenizer *tokenizer
 *   The tokenizer whose text grows.
 * @param size_t level
 *   The number of arrays and objects around the members, with this object.
 *
 * @return int
 *   0 on success; otherwise 1, with the reason in errno.
 */
static int encode_object(const struct json *object, struct string_tokenizer *tokenizer, size_t level) {
  if (append_part(tokenizer, "{") != 0) {
    return 1;
  }

  // A node with a key is the first member itself. Without a key, its value is the chain of
  // the members, and its next link belongs to the chain that holds the object, such as the
  // elements of an array.
  const struct json *first_member = (object->key != NULL) ? object : object->value;
  for (const struct json *member = first_member; member != NULL; member = member->next) {
    if (encode_member(member, tokenizer, level) != 0 || append_comma(tokenizer, member) != 0) {
      return 1;
    }
  }
  return append_part(tokenizer, "}");
}

/** {@inheritdoc} */
int json_encode_value(struct json *json_object, struct string_tokenizer *tokenizer, size_t level) {
  if (json_object == NULL) {
    return refuse_node();
  }
  // One level more than the limit is refused: json_decode() couldn't read the text again,
  // and the calls inside each other could use up the stack.
  if (json_is_container(json_object) && level >= JSON_MAX_DEPTH) {
    return refuse_node();
  }

  switch (json_object->type) {
  case JSON_OBJECT:
    return encode_object(json_object, tokenizer, level + 1);
  case JSON_ARRAY:
    return encode_array(json_object, tokenizer, level + 1);
  case JSON_STRING:
    return encode_string(json_object->value, tokenizer);
  case JSON_NUMBER:
    return encode_number(json_object->value, tokenizer);
  case JSON_BOOLEAN:
    return encode_boolean(json_object->value, tokenizer);
  case JSON_NULL:
    return append_part(tokenizer, "null");
  default:
    // The caller made the node with a number that is no type.
    return refuse_node();
  }
}
