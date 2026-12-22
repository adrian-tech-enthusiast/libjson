#ifndef JSON_DESTROY_UNIT_TESTS_H
#define JSON_DESTROY_UNIT_TESTS_H

/**
 * Runs the JSON destroy unit tests.
 *
 * This function checks json_destroy on the NULL object, on a decoded
 * nested document, on a builder-built nested document, and on a chain of
 * one million sibling nodes, and checks json_destroy_multiple on an array
 * of nested documents with a NULL slot, and at the zero and negative sizes.
 * The checks pass when the destroys complete and the chain holds its nodes;
 * the memory checks that run the tests — LeakSanitizer and Valgrind's
 * Memcheck — fail the run while any node of a document leaks. If a check
 * fails, an error message is printed to stderr.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_destroy_unit_tests(void);

#endif // JSON_DESTROY_UNIT_TESTS_H
