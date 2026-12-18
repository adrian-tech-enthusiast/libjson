#!/bin/bash
#
# @file analyzer.sh
# @brief Builds the dependencies and compiles the test app with gcc's static analyzer.
#
# This script is the CI static analyzer job of issue #5. It builds the public
# dependencies (libstr, libfile) from source at their pinned tags, then compiles
# the test app, which covers every source file of the library, with gcc's static
# analyzer. The flags are the build's own, which already include -Werror, so
# every analyzer report is an error and the job goes red; the analyzer is a
# compile-time check, so the tests are not run here. Everything goes into
# directories under build/, so the script needs no sudo and changes no system
# file.
#
# @usage
# Run this script from the root of the project:
#   .github/analyzer.sh;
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

# CPU target; a caller may export MARCH before running the script.
MARCH=${MARCH:-x86-64-v2};

# Load helper functions.
SCRIPT_DIR=$(dirname "$(readlink -f "$0")");
source "$SCRIPT_DIR/helper.sh";

# Global settings.
BASE_NAME='libjson';   # Base name for the project.
PROJECT_PATH=$(pwd);   # Root path of the project.
DEPS_PATH="$PROJECT_PATH/build/analyzer/deps";     # Cloned dependency sources.
PREFIX_PATH="$PROJECT_PATH/build/analyzer/prefix"; # Libraries and headers to link.
BUILD_PATH="$PROJECT_PATH/build/analyzer/build";   # Build directory for the app.
BIN_PATH="$PROJECT_PATH/build/analyzer/bin";       # Output directory for the app.
APP_NAME="$BASE_NAME.app";                         # Name of the test app.
LIBSTR_TAG='v2.0.0';   # Pinned tag of libstr (same pin as install_from_remote.sh).
LIBFILE_TAG='v1.0.2';  # Pinned tag of libfile (same pin as install_from_remote.sh).

# Clean the previous dependency sources and build outputs.
clean_directory "$DEPS_PATH";
clean_directory "$BUILD_PATH";
clean_directory "$BIN_PATH";

# Build the dependencies from source at their pinned tags, without the analyzer.
build_dependency_library 'libstr' "$LIBSTR_TAG" "$DEPS_PATH/libstr" "$PREFIX_PATH" "";
build_dependency_library 'libfile' "$LIBFILE_TAG" "$DEPS_PATH/libfile" "$PREFIX_PATH" "";

# Get the test app files to compile.
TEST_CODE_SEARCH_PATHS="$PROJECT_PATH/include $PROJECT_PATH/src $PROJECT_PATH/tests";
app_files_to_compile=$(get_files_to_compile "$TEST_CODE_SEARCH_PATHS");

# Compile the test app with the static analyzer; -Werror turns every analyzer
# report into an error, so the job fails when there is one.
cd "$BUILD_PATH" || exit;
gcc -O3 -march="$MARCH" -g -fpic -save-temps -Wall -Werror -std=c11 -pedantic-errors $FAMILY_FLAGS -fanalyzer -I"$PREFIX_PATH/include" -o "$BIN_PATH/$APP_NAME" $app_files_to_compile -L"$PREFIX_PATH/lib" -lfile -lstr;
if [ $? -ne 0 ]; then
  echo "Analyze Failed! The static analyzer reported errors (or the build did).";
  exit 1;
fi;

# Go back to where we were before.
cd "$PROJECT_PATH" || exit;

# All clear.
echo "The static analyzer reported nothing.";
