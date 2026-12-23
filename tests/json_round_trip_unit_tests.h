#ifndef JSON_ROUND_TRIP_UNIT_TESTS_H
#define JSON_ROUND_TRIP_UNIT_TESTS_H

/**
 * Runs the JSON round-trip unit tests.
 *
 * This function checks the round-trip the issue asks for: random valid
 * documents must decode and encode back to the same text. It builds 50
 * random documents with the generator of libprng and a fixed seed - nested objects and
 * arrays, arrays of objects, and every value type, within bounds of depth 4,
 * 3 children per container and 8 characters per string - encodes each one,
 * decodes the text back to a tree, and encodes that tree again, requiring
 * the two encodings to be byte for byte the same text. It then feeds 200
 * random printable-ASCII inputs to json_decode: the decode must not crash,
 * and every input that decodes must hold a tree that encodes, decodes and
 * re-encodes unchanged. The same holds for 200 random documents in which one
 * character was replaced by another. The checks destroy every tree they hold, so the
 * memory checks that run the tests - CI's LeakSanitizer run and Valgrind's
 * Memcheck - fail the run while any block leaks. If a check fails, an error
 * message is printed to stderr.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_round_trip_unit_tests(void);

#endif // JSON_ROUND_TRIP_UNIT_TESTS_H
