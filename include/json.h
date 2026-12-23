#ifndef JSON_H
#define JSON_H

#include <stddef.h>

/**
 * How deep arrays and objects may lie inside each other in a JSON text. Each [
 * and each { on the way to a value is one level, also an empty one: [[]] has two.
 */
#define JSON_MAX_DEPTH 512

/**
 * Supported JSON Data Types.
 *
 * In JSON, values must be one of the following data types:
 */
enum json_type {
  JSON_STRING,
  JSON_NUMBER,
  JSON_OBJECT,
  JSON_ARRAY,
  JSON_BOOLEAN,
  JSON_NULL
};

/**
 * The data struct definition for an individual JSON object.
 */
struct json {

  /**
   * Pointer to the next JSON object in the chain.
   *
   * Allow you to walk array/object chains.
   *
   * @var struct json *next.
   */
  struct json *next;

  /**
   * Pointer to the prev JSON object in the chain.
   *
   * Allow you to walk array/object chains.
   *
   * @var struct json *prev.
   */
  struct json *prev;

  /**
   * The type of data that is stored in the current entry/node.
   *
   * @see enum json_type.
   *
   * @var enum json_type type.
   */
  enum json_type type;

  /**
   * The key for the current entry/node.
   *
   * @var char *key.
   */
  char *key;

  /**
   * The value for the current entry/node.
   *
   * @var void *value.
   */
  void *value;

  /**
   * The last child of an array or an object, or NULL when it isn't known.
   *
   * json_push() sets it, so that it finds the end without a walk along all
   * children. A program that changes the chain of the children by hand sets it
   * to NULL afterwards.
   *
   * @var struct json *last_child.
   */
  struct json *last_child;
};

/**
 * Create a new JSON object instance.
 *
 * @param enum json_type type
 *   The Supported JSON Data Type.
 * @param void *value
 *   The pointer value.
 *
 * @return struct json*
 *   The pointer to the json instance, otherwise NULL.
 */
struct json *json_create(enum json_type type, void *value);

/**
 * Takes a JSON encoded string and converts it into a JSON object.
 *
 * The input is one JSON value with optional whitespace around it: space,
 * tab, line feed and carriage return (RFC 8259, section 2). Any character
 * other than whitespace after the value fails the decode, and the return
 * is NULL, instead of a tree that drops the text after the value; an input
 * that holds no value, empty or whitespace only, also returns NULL.
 *
 * The same four characters may stand between two parts of the text, and no
 * other: a control character or a letter there fails the decode. So does a text
 * that is nested deeper than JSON_MAX_DEPTH levels.
 *
 * The strings and the keys of the tree hold their real characters (RFC 8259,
 * section 7): \n becomes a line break, and \uXXXX becomes UTF-8. A string that
 * never closes, an escape that JSON doesn't have, half of a surrogate pair and a
 * control character that isn't escaped fail the decode. So does \u0000, because
 * a C text can't hold it. The bytes above 127 are kept as they are: the function
 * doesn't check that they are UTF-8.
 *
 * The decimal sign of a number is a point, whatever language the program has set.
 * A number that is too large for a double fails the decode.
 *
 * @param const char *json_string
 *   The json string being decoded.
 *
 * @return struct json*
 *   The pointer to the JSON object, otherwise NULL.
 */
struct json *json_decode(const char *json_string);

/**
 * Returns a string containing the JSON representation of the supplied JSON object.
 *
 * JSON has no NaN or infinity (RFC 8259, section 6): a tree holding a NaN or
 * an infinite number fails to encode, and the return is NULL, instead of text
 * json_decode cannot read back. The same is true of a tree that is nested
 * deeper than JSON_MAX_DEPTH levels.
 *
 * In a string or a key, a quote, a backslash and each control character are
 * written as an escape. All other characters stay as they are, so a text in
 * UTF-8 gives JSON in UTF-8. The decimal sign of a number is a point, whatever
 * language the program has set.
 *
 * @param struct json *object
 *   The JSON object being encoded.
 *
 * @return char*
 *   The string pointer containing the JSON representation, otherwise NULL.
 */
char *json_encode(struct json *object);

/**
 * Free the memory associated to a JSON object.
 *
 * Frees the node, its following siblings in the chain, and everything
 * below them: a container's children are freed with it. One loop frees all of
 * them, so an array of any length and a tree of any depth are freed without
 * overflowing the stack.
 *
 * A child pushed with json_push() belongs to its container from then on:
 * destroying the container frees the child, so the caller must not
 * destroy it again.
 *
 * @param struct json *object
 *   The JSON object to be cleaned.
 */
void json_destroy(struct json *object);

/**
 * Frees the memory associated with multiple JSON objects.
 *
 * This function deallocates memory used by an array of JSON objects and their contents.
 *
 * @param struct json **items
 *   An array of pointers to JSON objects to be destroyed.
 * @param int size
 *   The number of JSON objects in the array.
 */
void json_destroy_multiple(struct json **items, int size);

/**
 * Reads the given JSON file path and decodes its contents.
 *
 * @param const char *filepath
 *   The filepath with the JSON content.
 *
 * @return struct json*
 *   The pointer to the JSON object, otherwise NULL.
 */
struct json *json_open(const char *filepath);

/**
 * Saves the given JSON object to the given file path.
 *
 * @param struct json *json_object
 *   The JSON object to save.
 * @param const char *filepath
 *   The filepath with the JSON content.
 *
 * @return int
 *   Returns 0 when the JSON file was saved, otherwise 1.
 */
int json_save(struct json *json_object, const char *filepath);

/**
 * Find node in the given JSON object.
 *
 * An object built with json_empty_object() and json_push(), and an object
 * element of a decoded array, is one node without a key whose value is the
 * chain of its members: the search looks for each segment in that chain, so
 * both behave like a decoded object.
 *
 * @param struct json *object
 *   The JSON object to search.
 * @param const char *path
 *   The path to find the node.
 * @param const char delimiter
 *   The path delimiter.
 *
 * @return struct json*
 *   The pointer to the JSON node object, if found; otherwise NULL.
 */
struct json *json_find_node(struct json *object, const char *path, const char delimiter);

/**
 * Find node by index in the given JSON object.
 *
 * When the node is an array, the element at the given index is found,
 * counting from 0; a negative index, or one past the last element, finds
 * nothing. On any other node, the object member whose key is the index's
 * digits is found.
 *
 * @param struct json *object
 *   The JSON object or array to search.
 * @param const int index
 *   The index to search.
 *
 * @return struct json*
 *   The pointer to the JSON node object, if found; otherwise NULL.
 */
struct json *json_find_node_by_index(struct json *object, const int index);

/**
 * Counts the elements of an array, or the entries of an object.
 *
 * It counts what json_encode() writes between the outer brackets: an element
 * that is null counts, and the elements inside another element don't. The
 * function walks along all of them.
 *
 * An object that json_object() made has one entry, the key it was made with.
 * json_find_node() gives what was pushed into it.
 *
 * @param const struct json *container
 *   The array or the object, such as json_find_node() returns it.
 *
 * @return size_t
 *   The number of elements or entries. 0 when there is none, when the pointer is
 *   NULL, or when the node is no array and no object.
 */
size_t json_count(const struct json *container);

/**
 * Converts a JSON value to a double.
 *
 * This function can't see whether the value is a double. json_node_to_double()
 * checks it.
 *
 * @param void *value
 *   Pointer to the JSON value, which must be stored as a double.
 *
 * @return double
 *   The double value extracted from the JSON value, or NaN when the pointer is
 *   NULL.
 */
double json_value_to_double(void *value);

/**
 * Converts a JSON number value to an integer.
 *
 * This function can't see whether the value is a double, and its 0 can be a
 * number or a refusal. json_node_to_int() tells both apart.
 *
 * @param void *value
 *   Pointer to the JSON value, which must be a number stored as a double.
 *
 * @return int
 *   The number without its decimals, or 0 when the pointer is NULL, the number is
 *   NaN, or no int holds it.
 */
int json_number_value_to_int(void *value);

/**
 * Converts a JSON number string value to a long double.
 *
 * This function converts the numeric string in the JSON value to a long double.
 * It can't see whether the value is a string. json_node_to_long_double() checks
 * it.
 *
 * @param void *value
 *   Pointer to the JSON value, which must be a numeric string.
 *
 * @return long double
 *   The long double value parsed from the numeric string. When the pointer is
 *   NULL or the string isn't one number, 0 with the reason in errno.
 */
long double json_number_string_value_to_long_double(void *value);

/**
 * Reads the number of a node, or refuses the node.
 *
 * @param const struct json *node
 *   The node, such as json_find_node() returns it.
 * @param double *value_out
 *   Receives the number, on success only.
 *
 * @return int
 *   0 on success. 1 when a pointer is NULL, or the node isn't a JSON_NUMBER with
 *   a value.
 */
int json_node_to_double(const struct json *node, double *value_out);

/**
 * Reads the number of a node as an int, or refuses the node.
 *
 * The decimals are cut off: 2.75 gives 2, and -2.75 gives -2.
 *
 * @param const struct json *node
 *   The node, such as json_find_node() returns it.
 * @param int *value_out
 *   Receives the number, on success only.
 *
 * @return int
 *   0 on success. 1 when a pointer is NULL, the node isn't a JSON_NUMBER with a
 *   value, the number is NaN, or no int holds it.
 */
int json_node_to_int(const struct json *node, int *value_out);

/**
 * Reads the number in the string of a node, or refuses the node.
 *
 * It is for the strings that json_number_string() and
 * json_object_number_string() write.
 *
 * @param const struct json *node
 *   The node, such as json_find_node() returns it.
 * @param long double *value_out
 *   Receives the number, on success only.
 *
 * @return int
 *   0 on success. 1 when a pointer is NULL, the node isn't a JSON_STRING with a
 *   value, or the string isn't one number.
 */
int json_node_to_long_double(const struct json *node, long double *value_out);

/**
 * Retrieves an array from a JSON object based on the specified path.
 *
 * This function finds a JSON node at the given path and retrieves it if it
 * is of type JSON_ARRAY.
 *
 * @param struct json *json_object
 *   Pointer to the JSON object from which to retrieve the array.
 * @param const char *path
 *   Path to the JSON node.
 *
 * @return struct json*
 *   Pointer to the JSON array if found and of type JSON_ARRAY, otherwise NULL.
 *   An empty array gives NULL too; json_find_node() gives it.
 */
struct json *json_get_array(struct json *json_object, const char *path);

/**
 * Retrieves an object from a JSON object based on the specified path.
 *
 * This function searches for a JSON node at the specified path and returns
 * it if it is of type JSON_OBJECT. If the node does not exist or is not
 * an object, the function returns NULL.
 *
 * @param struct json *json_object
 *   Pointer to the JSON object from which the JSON object is to be retrieved.
 * @param const char *path
 *   The path to the JSON node to be retrieved.
 *
 * @return struct json*
 *   Pointer to the JSON object if found and of type JSON_OBJECT, otherwise NULL.
 *   An empty object gives NULL too; json_find_node() gives it.
 */
struct json *json_get_object(struct json *json_object, const char *path);

/**
 * Retrieves a numeric value from a JSON object based on the specified path.
 *
 * This function finds a JSON node at the given path and retrieves its value if
 * it is of type JSON_NUMBER.
 *
 * @param struct json *json_object
 *   Pointer to the JSON object from which to retrieve the value.
 * @param const char *path
 *   Path to the JSON node.
 *
 * @return void*
 *   Pointer to the JSON value if found and of type JSON_NUMBER, otherwise NULL.
 */
void *json_get_number(struct json *json_object, const char *path);

/**
 * Retrieves a numeric string value from a JSON object based on the specified path.
 *
 * This function finds a JSON node at the given path and retrieves its value if
 * it is of type JSON_STRING.
 *
 * @param struct json *json_object
 *   Pointer to the JSON object from which to retrieve the value.
 * @param const char *path
 *   Path to the JSON node.
 *
 * @return void*
 *   Pointer to the JSON value if found and of type JSON_STRING, otherwise NULL.
 */
void *json_get_number_string(struct json *json_object, const char *path);

/**
 * Create a JSON string instance.
 *
 * @param const char *string
 *   The object string value.
 *
 * @return struct json*
 *   Returns the JSON string instance; otherwise, NULL.
 */
struct json *json_string(const char *string);

/**
 * Create a JSON number instance.
 *
 * @param const double number
 *   The object number value.
 *
 * @return struct json*
 *   Returns the JSON number instance; otherwise, NULL.
 */
struct json *json_number(const double number);

/**
 * Converts a double number to a JSON string representation.
 *
 * This function takes a double precision number and converts it into
 * a JSON string representation. It first converts the number to a
 * string using the `st_ldtos` function, and then creates a JSON object
 * using this string. If the conversion or the JSON object creation
 * fails, it returns NULL.
 *
 * @param const double number
 *   The object number value.
 *
 * @return struct json*
 *   Returns the JSON number string instance; otherwise, NULL.
 */
struct json *json_number_string(const double number);

/**
 * Create a JSON boolean instance.
 *
 * @param const int bool_value
 *   The boolean value as int.
 *
 * @return struct json*
 *   Returns the JSON boolean instance; otherwise, NULL.
 */
struct json *json_bool(const int bool_value);

/**
 * Create a JSON null instance.
 *
 * @return struct json*
 *   Returns the JSON null instance; otherwise, NULL.
 */
struct json *json_null(void);

/**
 * Create an empty JSON object instance.
 *
 * @return struct json*
 *   Returns the JSON object instance; otherwise, NULL.
 */
struct json *json_empty_object(void);

/**
 * Create a JSON object instance.
 *
 * @param const char *key
 *   The object key.
 * @param void *value
 *   The object value.
 *
 * @return struct json*
 *   Returns the JSON object instance; otherwise, NULL.
 */
struct json *json_object(const char *key, void *value);

/**
 * Create a JSON string object instance.
 *
 * @param const char *key
 *   The object key.
 * @param const char *string
 *   The object string value.
 *
 * @return struct json*
 *   Returns the JSON object instance; otherwise, NULL.
 */
struct json *json_object_string(const char *key, const char *string);

/**
 * Create a JSON number object instance.
 *
 * @param const char *key
 *   The object key.
 * @param const double number
 *   The object number value.
 *
 * @return struct json*
 *   Returns the JSON object instance; otherwise, NULL.
 */
struct json *json_object_number(const char *key, const double number);

/**
 * Creates a JSON number string object instance.
 *
 * This function creates a JSON object that represents a key-value pair where the value is a number string.
 *
 * @param const char *key
 *   The key for the JSON object.
 * @param const double number
 *   The numeric value for the JSON object.
 *
 * @return struct json*
 *   Returns a pointer to the created JSON object instance on success, or NULL on failure.
 */
struct json *json_object_number_string(const char *key, const double number);

/**
 * Create a JSON array instance.
 *
 * @return struct json*
 *   Returns the JSON array instance; otherwise, NULL.
 */
struct json *json_array(void);

/**
 * Add the given child JSON element to the end of the container JSON.
 *
 * On success the child belongs to the container, and json_destroy() frees it with
 * the container. A refused child stays the caller's.
 *
 * @param struct json *container
 *   The container JSON instance: an array or an object.
 * @param struct json *child
 *   The child JSON instance.
 *
 * @return int
 *   0 on success, or 1 when a pointer is NULL or the container is neither an
 *   array nor an object. Nothing is changed then.
 */
int json_push(struct json *container, struct json *child);

/**
 * Adds multiple JSON items to a container JSON object.
 *
 * This function adds an array of JSON objects as children to a specified container JSON object.
 *
 * @param struct json *container
 *   The container JSON object to which the items will be added.
 * @param struct json **items
 *   An array of pointers to JSON objects to be added.
 * @param int size
 *   The number of JSON objects in the array.
 *
 * @return int
 *   Returns 0 if all items were successfully added; otherwise, returns 1 if any addition failed.
 */
int json_push_multiple(struct json *container, struct json **items, int size);

#endif // JSON_H
