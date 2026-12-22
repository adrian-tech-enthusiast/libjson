#ifndef JSON_DECODE_UNIT_TESTS_H
#define JSON_DECODE_UNIT_TESTS_H

/**
 * Runs the JSON decode unit tests.
 *
 * This function decodes a JSON string representing employee data, checks specific attributes
 * (name, age, and city) against expected values, and prints the decoded values if they match.
 * It then decodes arrays of objects and encodes each decoded document back, checking that every
 * document encodes back unchanged, so each object element stays apart from the next element.
 * If decoding fails or any check fails, appropriate error messages are printed to stderr.
 *
 * @return int
 *   EXIT_SUCCESS if all tests pass, otherwise EXIT_FAILURE.
 */
int run_json_decode_unit_tests(void);

#endif // JSON_DECODE_UNIT_TESTS_H
