#!/bin/bash
#
# @file valgrind.sh
# @brief Builds the dependencies and the test app without the sanitizers, and runs
#        the tests under Valgrind's Memcheck.
#
# This script is the CI Valgrind job of issue #5. It builds the public
# dependencies (libstr, libfile) from source at their pinned tags, and the test
# app against them, without the sanitizers and for the portable target, which is
# the build Memcheck requires; then it runs the tests under Valgrind's Memcheck,
# and any error fails the job. Everything goes into directories under build/, so
# the script needs no sudo and changes no system file.
#
# @usage
# Run this script from the root of the project:
#   .github/valgrind.sh;
#
# Global settings:
# - BASE_NAME: Base name for the project.
# - PROJECT_PATH: Root path of the project.
# - MARCH: CPU target passed to gcc's -march flag; the portable CI target, which
#   Valgrind requires (it may not handle -march=native instructions).
# - DEPS_PATH: Directory for the cloned dependency sources.
# - PREFIX_PATH: Local prefix for the dependency libraries and headers.
# - BUILD_PATH: Build directory for the test app.
# - BIN_PATH: Output directory for the test app.
# - APP_NAME: Name of the test app.
# - LIBSTR_TAG: Pinned tag of libstr, the one install_from_remote.sh pins.
# - LIBFILE_TAG: Pinned tag of libfile, the one install_from_remote.sh pins.
# - VALGRIND_FLAGS: The Memcheck flags: fail on any error, report every leak kind
#   that counts, and track where uninitialized values come from.

# CPU target; Valgrind needs the portable target, so this is the default.
MARCH=${MARCH:-x86-64-v2};

# Load helper functions.
SCRIPT_DIR=$(dirname "$(readlink -f "$0")");
source "$SCRIPT_DIR/helper.sh";

# Global settings.
BASE_NAME='libjson';   # Base name for the project.
PROJECT_PATH=$(pwd);   # Root path of the project.
DEPS_PATH="$PROJECT_PATH/build/valgrind/deps";     # Cloned dependency sources.
PREFIX_PATH="$PROJECT_PATH/build/valgrind/prefix"; # Libraries and headers to link.
BUILD_PATH="$PROJECT_PATH/build/valgrind/build";   # Build directory for the app.
BIN_PATH="$PROJECT_PATH/build/valgrind/bin";       # Output directory for the app.
APP_NAME="$BASE_NAME.app";                         # Name of the test app.
LIBSTR_TAG='v2.1.0';   # Pinned tag of libstr (same pin as install_from_remote.sh).
LIBFILE_TAG='v1.0.2';  # Pinned tag of libfile (same pin as install_from_remote.sh).
VALGRIND_FLAGS='--error-exitcode=1 --leak-check=full --errors-for-leak-kinds=definite,indirect --track-origins=yes';

# Check that Valgrind is installed; the CI job installs it, and a host that has
# it needs nothing.
if ! command -v valgrind > /dev/null; then
  echo "Valgrind is not installed; the tests cannot run under Memcheck.";
  exit 1;
fi;

# Clean the previous dependency sources and build outputs.
clean_directory "$DEPS_PATH";
clean_directory "$BUILD_PATH";
clean_directory "$BIN_PATH";

# Build the dependencies from source at their pinned tags, without the sanitizers.
build_dependency_library 'libstr' "$LIBSTR_TAG" "$DEPS_PATH/libstr" "$PREFIX_PATH" "";
build_dependency_library 'libfile' "$LIBFILE_TAG" "$DEPS_PATH/libfile" "$PREFIX_PATH" "";

# Get the test app files to compile.
TEST_CODE_SEARCH_PATHS="$PROJECT_PATH/include $PROJECT_PATH/src $PROJECT_PATH/tests";
app_files_to_compile=$(get_files_to_compile "$TEST_CODE_SEARCH_PATHS");

# Compile the test app for the portable target, against the prefix. The app
# links the allocation wrapper (-DJSON_TEST_MALLOC_WRAPPER, -Wl,--wrap=malloc
# and -Wl,--wrap=st_copy_string), so the allocation failure tests run too,
# and Memcheck checks that every failure path frees what it allocated
# (issue #22); see tests/malloc_wrapper.c.
cd "$BUILD_PATH" || exit;
gcc -O3 -march="$MARCH" -g -fpic -save-temps -Wall -Werror -std=c11 -pedantic-errors $FAMILY_FLAGS -DJSON_TEST_MALLOC_WRAPPER -Wl,--wrap=malloc -Wl,--wrap=st_copy_string -I"$PREFIX_PATH/include" -o "$BIN_PATH/$APP_NAME" $app_files_to_compile -L"$PREFIX_PATH/lib" -lfile -lstr;
if [ $? -ne 0 ]; then
  echo "Compile Failed!";
  exit 1;
fi;

# Go back to where we were before.
cd "$PROJECT_PATH" || exit;

# Run the tests under Valgrind's Memcheck; any error fails the job.
export LD_LIBRARY_PATH="$PREFIX_PATH/lib";
valgrind $VALGRIND_FLAGS "$BIN_PATH/$APP_NAME";
TEST_STATUS=$?;
if [ $TEST_STATUS -ne 0 ]; then
  echo "Test Failed! Valgrind found errors, or a test failed (exit status $TEST_STATUS).";
  exit $TEST_STATUS;
fi;

# All clear.
echo "The tests passed under Valgrind's Memcheck.";
