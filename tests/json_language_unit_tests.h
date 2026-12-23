#ifndef JSON_LANGUAGE_UNIT_TESTS_H
#define JSON_LANGUAGE_UNIT_TESTS_H

/**
 * Run the tests of numbers in programs that are set to another language.
 *
 * Many languages write 1,5 where JSON writes 1.5. The texts and the numbers must
 * be the same in all of them. A language that the machine doesn't have is
 * skipped, and the test says so.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int run_json_language_unit_tests(void);

#endif // JSON_LANGUAGE_UNIT_TESTS_H
