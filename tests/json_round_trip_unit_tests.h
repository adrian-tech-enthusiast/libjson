/**
 * @file json_round_trip_unit_tests.h
 * @brief The tests with random trees and random texts.
 */

#ifndef JSON_ROUND_TRIP_UNIT_TESTS_H
#define JSON_ROUND_TRIP_UNIT_TESTS_H

/**
 * Test that random trees are the same after they were written and read.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_json_round_trip_unit_tests(void);

#endif // JSON_ROUND_TRIP_UNIT_TESTS_H
