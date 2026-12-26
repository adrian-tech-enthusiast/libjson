#include <errno.h>
#include <math.h>
#include "encoder.h"
#include "escape.h"

/**
 * Refuses a node that can't be written as JSON.
 *
 * @return int
 *   1, for the caller to return, with EINVAL in errno.
 */
static int refuse_node(void) {
  errno = EINVAL;
  return 1;
}

/**
 * Says whether libstr could append something.
 *
 * It got everything that it needs, so only the memory can have been missing.
 *
 * @param const int status
 *   What the function of libstr returned.
 *
 * @return int
 *   0 on success; otherwise 1, with ENOMEM in errno.
 */
static int check_memory(const int status) {
  if (status != 0) {
    errno = ENOMEM;
    return 1;
  }
  return 0;
}

/**
 * Appends a part of the text that needs no escapes.
 *
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 * @param const char *part
 *   The part.
 *
 * @return int
 *   0 on success; otherwise 1, with ENOMEM in errno.
 */
static int append_part(struct string_tokenizer *tokenizer, const char *part) {
  const int status = st_append_string(tokenizer, part);
  return check_memory(status);
}

/**
 * Encodes a JSON string value.
 *
 * @param const char *value
 *   The value of the node, or NULL.
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 *
 * @return int
 *   0 on success; otherwise 1, with the reason in errno.
 */
static int encode_string(const char *value, struct string_tokenizer *tokenizer) {
  // A string without a value fails to encode, like any other invalid node.
  if (value == NULL) {
    return refuse_node();
  }
  const int status = json_write_string(tokenizer, value);
  return check_memory(status);
}

/**
 * Encodes a JSON number value.
 *
 * @param const double *value
 *   The value of the node, or NULL.
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 *
 * @return int
 *   0 on success; otherwise 1, with the reason in errno.
 */
static int encode_number(const double *value, struct string_tokenizer *tokenizer) {
  // JSON has no NaN or infinity (RFC 8259, section 6): a number holding one
  // fails the encode, instead of writing text json_decode cannot read back.
  if (value == NULL || isfinite(*value) == 0) {
    return refuse_node();
  }
  const int status = st_append_double(tokenizer, value);
  return check_memory(status);
}

/**
 * Encodes a JSON boolean value.
 *
 * @param const int *value
 *   The value of the node, or NULL.
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 *
 * @return int
 *   0 on success; otherwise 1, with the reason in errno.
 */
static int encode_boolean(const int *value, struct string_tokenizer *tokenizer) {
  // A boolean without a value fails to encode, like any other invalid node.
  if (value == NULL) {
    return refuse_node();
  }
  // Any non-zero value is true.
  return append_part(tokenizer, (*value != 0) ? "true" : "false");
}

/**
 * Encodes a JSON array value.
 *
 * @param struct json *json_object
 *   The node to encode, of the type JSON_ARRAY.
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 * @param size_t level
 *   The number of arrays and objects around the elements, with this array.
 *
 * @return int
 *   0 on success; otherwise 1, with the reason in errno.
 */
static int encode_array(struct json *json_object, struct string_tokenizer *tokenizer, size_t level) {
  if (append_part(tokenizer, "[") != 0) {
    return 1;
  }
  // An empty array has no value, and becomes [].
  struct json *current = json_object->value;
  while (current != NULL) {
    if (json_encode_value(current, tokenizer, level) != 0) {
      return 1;
    }
    // A comma stands between two elements.
    if (current->next != NULL && append_part(tokenizer, ",") != 0) {
      return 1;
    }
    current = current->next;
  }
  return append_part(tokenizer, "]");
}

/**
 * Encodes one member of an object: its key, a colon and its value.
 *
 * @param const struct json *member
 *   The node of the member.
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 * @param size_t level
 *   The number of arrays and objects around the value, with the member's object.
 *
 * @return int
 *   0 on success; otherwise 1, with the reason in errno.
 */
static int encode_member(const struct json *member, struct string_tokenizer *tokenizer, size_t level) {
  // A member without a key or a value fails the encode, instead of writing
  // invalid text such as {,"b":1}, which json_decode cannot read back.
  if (member->key == NULL || member->value == NULL) {
    return refuse_node();
  }
  if (encode_string(member->key, tokenizer) != 0) {
    return 1;
  }
  if (append_part(tokenizer, ":") != 0) {
    return 1;
  }
  return json_encode_value(member->value, tokenizer, level);
}

/**
 * Encodes a JSON object value.
 *
 * @param const struct json *json_object
 *   The node to encode, of the type JSON_OBJECT.
 * @param struct string_tokenizer *tokenizer
 *   The string tokenizer instance.
 * @param size_t level
 *   The number of arrays and objects around the members, with this object.
 *
 * @return int
 *   0 on success; otherwise 1, with the reason in errno.
 */
static int encode_object(const struct json *json_object, struct string_tokenizer *tokenizer, size_t level) {
  if (append_part(tokenizer, "{") != 0) {
    return 1;
  }
  // A node with a key is the first member itself. Without a key, its value is the
  // chain of the members, and its next link belongs to the chain that holds the
  // object, such as the elements of an array.
  const struct json *current = json_object;
  if (json_object->key == NULL) {
    current = json_object->value;
  }
  // An empty object has no member, and becomes {}.
  while (current != NULL) {
    if (encode_member(current, tokenizer, level) != 0) {
      return 1;
    }
    // A comma stands between two members.
    if (current->next != NULL && append_part(tokenizer, ",") != 0) {
      return 1;
    }
    current = current->next;
  }
  return append_part(tokenizer, "}");
}

/** {@inheritdoc} */
int json_encode_value(struct json *json_object, struct string_tokenizer *tokenizer, size_t level) {
  if (json_object == NULL) {
    return refuse_node();
  }
  // One level more than the limit is refused: json_decode() couldn't read the
  // text again, and the calls inside each other could use up the stack.
  const int is_container = (json_object->type == JSON_OBJECT || json_object->type == JSON_ARRAY);
  if (is_container == 1 && level >= JSON_MAX_DEPTH) {
    return refuse_node();
  }
  // The type of the node says how its value is written.
  if (json_object->type == JSON_OBJECT) {
    return encode_object(json_object, tokenizer, level + 1);
  }
  if (json_object->type == JSON_ARRAY) {
    return encode_array(json_object, tokenizer, level + 1);
  }
  if (json_object->type == JSON_STRING) {
    return encode_string(json_object->value, tokenizer);
  }
  if (json_object->type == JSON_NUMBER) {
    return encode_number(json_object->value, tokenizer);
  }
  if (json_object->type == JSON_BOOLEAN) {
    return encode_boolean(json_object->value, tokenizer);
  }
  if (json_object->type == JSON_NULL) {
    return append_part(tokenizer, "null");
  }
  // The library knows no other type.
  return refuse_node();
}
