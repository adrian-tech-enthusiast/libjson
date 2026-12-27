/**
 * @file json_decode_unit_tests.h
 * @brief The tests of json_decode().
 */

#ifndef JSON_DECODE_UNIT_TESTS_H
#define JSON_DECODE_UNIT_TESTS_H

/**
 * Test right texts and wrong ones, and every damaged copy of a text.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_json_decode_unit_tests(void);

#endif // JSON_DECODE_UNIT_TESTS_H
