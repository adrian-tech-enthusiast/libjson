/**
 * @file json_save_unit_tests.h
 * @brief The tests of json_save().
 */

#ifndef JSON_SAVE_UNIT_TESTS_H
#define JSON_SAVE_UNIT_TESTS_H

/**
 * Test the text in the file, a folder that isn't there, and a tree without a text.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed; otherwise EXIT_FAILURE.
 */
int run_json_save_unit_tests(void);

#endif // JSON_SAVE_UNIT_TESTS_H
