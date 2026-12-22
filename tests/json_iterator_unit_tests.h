#ifndef JSON_ITERATOR_UNIT_TESTS_H
#define JSON_ITERATOR_UNIT_TESTS_H

/**
 * Runs the JSON iterator unit tests.
 *
 * This function builds a nested JSON object with the builder functions, then
 * checks that json_find_node finds the node at each nested path: it verifies
 * the type and the value of the node found for the paths "employee.name",
 * "employee.age" and "employee.city". It then checks the lookups that must
 * return NULL instead of crashing: a NULL object, a NULL path, an empty
 * object, a path through an array ("items.0"), and a path whose segment is a
 * prefix of a key ("employee.nam"). It also checks that json_find_node_by_index
 * returns an array's element by its position: the elements 0 and 1 of the array
 * at "items" in {"items":[10,20]} are found, with their values, while index 2,
 * past the last element, index -1, and index 0 of an empty array return NULL.
 * It also checks that "employee..name" finds the same node as "employee.name",
 * empty segments being skipped. It also checks that an object built with
 * json_empty_object() and json_push — one node without a key whose value is
 * the chain of its members — and its decoded version find the same nodes for
 * every path, that a built object finds its own members (the issue's
 * reproduction), and that json_find_node finds the members of a decoded
 * array's object elements, each element's member found in that element. It
 * also checks that json_find_node_by_index finds an object's members by the
 * index's digits, and that json_get_array, json_get_object, json_get_number
 * and json_get_number_string find only the node type each function documents,
 * returning NULL for a member of another type, for a missing path, and for a
 * NULL object. If a lookup fails, returns where NULL is
 * expected, or the node at a path does not hold the expected value, an error
 * message is printed to stderr.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_iterator_unit_tests(void);

#endif // JSON_ITERATOR_UNIT_TESTS_H
