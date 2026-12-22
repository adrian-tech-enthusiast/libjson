#ifndef JSON_BUILDER_UNIT_TESTS_H
#define JSON_BUILDER_UNIT_TESTS_H

/**
 * Runs the JSON builder unit tests.
 *
 * This function checks the builders the memory checks found leaks in, and
 * the builders the audit lists as untested. It calls json_object_number_string
 * three times with the same key and number, checks each node the call builds,
 * and destroys each node, so the heap checks that run the tests - CI's
 * LeakSanitizer run and Valgrind's Memcheck - see every string the builder
 * converts. It then checks json_string holds its own copy of the text,
 * json_bool and json_null build the node of their type, json_number_string
 * holds the number's conversion, json_create sets every field of the node it
 * builds, and json_push_multiple adds the items in order and refuses a NULL
 * container, NULL items and a NULL item. If a check fails, an error message
 * is printed to stderr.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_builder_unit_tests(void);

#endif // JSON_BUILDER_UNIT_TESTS_H
