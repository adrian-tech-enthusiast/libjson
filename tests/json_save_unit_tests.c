#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <allocator.h>
#include <filehelper.h>
#include <test.h>
#include "../include/json.h"
#include "json_save_unit_tests.h"

/**
 * The file the success test saves the JSON object into; build/ is the
 * repository's output directory, and the test app runs from the
 * repository root.
 */
static const char *save_file_path = "build/json_save_unit_tests.json";

/**
 * The file the failure test saves into; its directory does not exist, so
 * the write fails.
 */
static const char *missing_dir_file_path = "build/json_save_unit_tests_missing_dir/output.json";

/**
 * The file the unencodable-object test saves into; the save must fail before
 * it writes, so no file may exist at this path.
 */
static const char *unencodable_file_path = "build/json_save_unit_tests_unencodable.json";

/**
 * Builds the object {"name":"John","age":30}.
 *
 * @return struct json*
 *   The object, which the caller destroys, or NULL when the memory is missing.
 */
static struct json *build_person(void) {
  struct json *object = json_empty_object();
  struct json *name_member = json_object_string("name", "John");
  int refused_count = json_push(object, name_member);
  struct json *age_member = json_object_number("age", 30);
  refused_count += json_push(object, age_member);
  if (refused_count != 0) {
    json_destroy(object);
    return NULL;
  }
  return object;
}

/**
 * Check json_save's success path: the object is saved to the file, and
 * the file holds the object's JSON encoding.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_save_to_file(void) {
  struct json *object = build_person();
  // Save the object; the write must succeed.
  const int status = json_save(object, save_file_path);
  int failures = unit_test_report("json_save()", object != NULL && status == 0, "an object is saved");
  json_destroy(object);

  // The file must hold the object's JSON encoding.
  char *saved = file_get_contents(save_file_path);
  const int is_right = (saved != NULL && strcmp(saved, "{\"name\":\"John\",\"age\":30}") == 0);
  failures += unit_test_report("json_save()", is_right, "the file holds the text of the object");
  allocator_free(saved);

  // Remove the test file; it is an output of the test run.
  remove(save_file_path);
  return failures;
}

/**
 * Check json_save's failure path: saving to a path under a directory
 * that does not exist reports the write failure.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_save_failure(void) {
  struct json *object = build_person();
  // Save to the missing directory; the write must fail.
  const int status = json_save(object, missing_dir_file_path);
  const int is_refused = (object != NULL && status == 1);
  json_destroy(object);
  return unit_test_report("json_save()", is_refused, "a missing folder gives 1");
}

/**
 * Check json_save's encode-failure path: saving a tree that holds a number
 * JSON has no text for reports the write failure and writes no file.
 *
 * JSON has no NaN (RFC 8259, section 6): the encode refuses a number
 * holding one, so the save must fail on the encode and must not write the
 * file. The check builds {"x": NAN}, saves it, and requires the failure
 * return and no file at the path.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_save_of_an_unencodable_object(void) {
  // Build the object to save: {"x": NAN}.
  struct json *object = json_empty_object();
  struct json *member = json_object_number("x", NAN);
  const int refused_count = json_push(object, member);

  // Save the object; the save must fail, because the encode refuses the NaN.
  const int status = json_save(object, unencodable_file_path);
  int failures = unit_test_report("json_save()", refused_count == 0 && status == 1, "an object with NaN gives 1");
  json_destroy(object);

  // The failed save must not write the file: remove() succeeds when it
  // removes a file, and fails when there is no file to remove, so a success
  // here means the failed save wrote the file.
  const int remove_status = remove(unencodable_file_path);
  failures += unit_test_report("json_save()", remove_status != 0, "an object with NaN leaves no file");
  return failures;
}

/** {@inheritdoc} */
int run_json_save_unit_tests(void) {
  int failures = check_save_to_file();
  failures += check_save_failure();
  failures += check_save_of_an_unencodable_object();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
