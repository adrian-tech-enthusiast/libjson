#ifndef JSON_LIMITS_UNIT_TESTS_H
#define JSON_LIMITS_UNIT_TESTS_H

/**
 * Runs the checks of what may stand between the parts of a JSON text, and of how
 * deep arrays and objects may lie inside each other.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int run_json_limits_unit_tests(void);

#endif // JSON_LIMITS_UNIT_TESTS_H
