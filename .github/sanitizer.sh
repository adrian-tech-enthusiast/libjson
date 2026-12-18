#!/bin/bash
#
# @file sanitizer.sh
# @brief Builds the dependencies and the test app with the sanitizers and runs the tests.
#
# This script is the CI sanitizer job of issue #5. It builds the public
# dependencies (libstr, libfile) from source at their pinned tags, and the test
# app against them, all with AddressSanitizer, UBSan and LeakSanitizer, so that
# the checks see inside the dependencies too; then it runs the tests, and any
# finding fails the job. Everything goes into directories under build/, so the
# script needs no sudo and changes no system file.
#
# @usage
# Run this script from the root of the project:
#   .github/sanitizer.sh;
#
# Global settings:
# - BASE_NAME: Base name for the project.
# - PROJECT_PATH: Root path of the project.
# - MARCH: CPU target passed to gcc's -march flag; the portable CI target.
# - DEPS_PATH: Directory for the cloned dependency sources.
# - PREFIX_PATH: Local prefix for the dependency libraries and headers.
# - BUILD_PATH: Build directory for the test app.
# - BIN_PATH: Output directory for the test app.
# - APP_NAME: Name of the test app.
# - LIBSTR_TAG: Pinned tag of libstr, the one install_from_remote.sh pins.
# - LIBFILE_TAG: Pinned tag of libfile, the one install_from_remote.sh pins.
# - SANITIZE_FLAGS: The three sanitizers, with no recovery, so the first
#   finding fails the run.

# CPU target; a caller may export MARCH before running the script.
MARCH=${MARCH:-x86-64-v2};

# Load helper functions.
SCRIPT_DIR=$(dirname "$(readlink -f "$0")");
source "$SCRIPT_DIR/helper.sh";

# Global settings.
BASE_NAME='libjson';   # Base name for the project.
PROJECT_PATH=$(pwd);   # Root path of the project.
DEPS_PATH="$PROJECT_PATH/build/sanitizers/deps";     # Cloned dependency sources.
PREFIX_PATH="$PROJECT_PATH/build/sanitizers/prefix"; # Libraries and headers to link.
BUILD_PATH="$PROJECT_PATH/build/sanitizers/build";   # Build directory for the app.
BIN_PATH="$PROJECT_PATH/build/sanitizers/bin";       # Output directory for the app.
APP_NAME="$BASE_NAME.app";                           # Name of the test app.
LIBSTR_TAG='v2.1.0';   # Pinned tag of libstr (same pin as install_from_remote.sh).
LIBFILE_TAG='v1.0.2';  # Pinned tag of libfile (same pin as install_from_remote.sh).
SANITIZE_FLAGS='-fsanitize=address,undefined,leak -fno-sanitize-recover=all';

# Clean the previous dependency sources and build outputs.
clean_directory "$DEPS_PATH";
clean_directory "$BUILD_PATH";
clean_directory "$BIN_PATH";

# Build the dependencies from source at their pinned tags, with the sanitizers.
build_dependency_library 'libstr' "$LIBSTR_TAG" "$DEPS_PATH/libstr" "$PREFIX_PATH" "$SANITIZE_FLAGS";
build_dependency_library 'libfile' "$LIBFILE_TAG" "$DEPS_PATH/libfile" "$PREFIX_PATH" "$SANITIZE_FLAGS";

# Get the test app files to compile.
TEST_CODE_SEARCH_PATHS="$PROJECT_PATH/include $PROJECT_PATH/src $PROJECT_PATH/tests";
app_files_to_compile=$(get_files_to_compile "$TEST_CODE_SEARCH_PATHS");

# Compile the test app with the sanitizers, against the prefix. The app links
# the allocation wrapper (-DJSON_TEST_MALLOC_WRAPPER, -Wl,--wrap=malloc and
# -Wl,--wrap=st_copy_string), so the allocation failure tests run too, and
# LeakSanitizer checks that every failure path frees what it allocated
# (issue #22); see tests/malloc_wrapper.c.
cd "$BUILD_PATH" || exit;
gcc -O3 -march="$MARCH" -g -fpic -save-temps -Wall -Werror -std=c11 -pedantic-errors $FAMILY_FLAGS $SANITIZE_FLAGS -DJSON_TEST_MALLOC_WRAPPER -Wl,--wrap=malloc -Wl,--wrap=st_copy_string -I"$PREFIX_PATH/include" -o "$BIN_PATH/$APP_NAME" $app_files_to_compile -L"$PREFIX_PATH/lib" -lfile -lstr;
if [ $? -ne 0 ]; then
  echo "Compile Failed!";
  exit 1;
fi;

# Go back to where we were before.
cd "$PROJECT_PATH" || exit;

# Run the tests under the sanitizers; any finding fails the job.
export LD_LIBRARY_PATH="$PREFIX_PATH/lib";
"$BIN_PATH/$APP_NAME";
TEST_STATUS=$?;
if [ $TEST_STATUS -ne 0 ]; then
  echo "Test Failed! A sanitizer found errors, or a test failed (exit status $TEST_STATUS).";
  exit $TEST_STATUS;
fi;

# All clear.
echo "The tests passed under AddressSanitizer, UBSan and LeakSanitizer.";
