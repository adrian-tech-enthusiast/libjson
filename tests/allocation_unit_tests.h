/**
 * @file allocation_unit_tests.h
 * @brief The tests of missing memory: each request of each job fails once.
 */

#ifndef ALLOCATION_UNIT_TESTS_H
#define ALLOCATION_UNIT_TESTS_H

/**
 * Test that each function that asks for memory says when it gets none, and leaves no block.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_allocation_unit_tests(void);

#endif // ALLOCATION_UNIT_TESTS_H
