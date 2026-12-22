#!/bin/bash
#
# @file sanitizer.sh
# @brief Builds the dependencies and the test app with the sanitizers, and runs the tests.
#
# This script is the CI sanitizer job of issue #8. It builds the public
# dependencies (libmatrixmath, libstr) from source at their pinned tags, and the
# test app against them, all with AddressSanitizer, UndefinedBehaviorSanitizer
# and LeakSanitizer, so that the checks see inside the dependencies too; then it
# runs the tests. LeakSanitizer runs at exit with AddressSanitizer on Linux, so
# the run covers all three checks, and any finding fails the job. Everything
# goes into directories under build/, so the script needs no sudo and changes no
# system file.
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
# - MATRIXMATH_TAG: Pinned tag of libmatrixmath, the one install_from_remote.sh pins.
# - LIBSTR_TAG: Pinned tag of libstr, the one install_from_remote.sh pins.
# - SANITIZER_FLAGS: The sanitizers, with no recovery, so the first finding fails
#   the run.
# - PRINT_APP_NAME: Name of the print test app, the library's second test program.
# - PRINT_CODE_FILES: Sources of the print app.
# - PRINT_OUTPUT_PATH: File the print app's output goes to, for the comparison.

# CPU target; a caller may export MARCH before running the script. Set before
# sourcing helper.sh, whose default is native.
MARCH=${MARCH:-x86-64-v2};

# Determine the directory of the script.
SCRIPT_DIR=$(dirname "$(readlink -f "$0")");
# Load helper functions.
source "$SCRIPT_DIR/helper.sh";

# Global settings.
BASE_NAME='libdataset';   # Base name for the project.
PROJECT_PATH=$(pwd);   # Root path of the project.
DEPS_PATH="$PROJECT_PATH/build/sanitizers/deps";     # Cloned dependency sources.
PREFIX_PATH="$PROJECT_PATH/build/sanitizers/prefix"; # Libraries and headers to link.
BUILD_PATH="$PROJECT_PATH/build/sanitizers/build";   # Build directory for the app.
BIN_PATH="$PROJECT_PATH/build/sanitizers/bin";       # Output directory for the app.
APP_NAME="$BASE_NAME.app";                           # Name of the test app.
MATRIXMATH_TAG='v2.0.0';   # Pinned tag of libmatrixmath (same pin as install_from_remote.sh).
LIBSTR_TAG='v2.1.0';   # Pinned tag of libstr (same pin as install_from_remote.sh).
SANITIZER_FLAGS='-fsanitize=address,undefined -fno-sanitize-recover=all';   # The sanitizers to build with.

# Print test app: the library's second test program, which prints the print
# functions' output for the build to compare with the expected file.
PRINT_APP_NAME="$BASE_NAME.print.app";   # Name of the print test app.
PRINT_CODE_FILES="$PROJECT_PATH/tests/print_main.c $PROJECT_PATH/src/dataset.c";   # Sources of the print app.
PRINT_OUTPUT_PATH="$BUILD_PATH/print_output.txt";   # File the print app's output goes to.

# Clean the previous dependency sources and build outputs.
clean_directory "$DEPS_PATH";
clean_directory "$BUILD_PATH";
clean_directory "$BIN_PATH";

# Build the dependencies from source at their pinned tags, with the sanitizers.
build_dependency_library 'libmatrixmath' "$MATRIXMATH_TAG" "$DEPS_PATH/libmatrixmath" "$PREFIX_PATH" "$SANITIZER_FLAGS";
build_dependency_library 'libstr' "$LIBSTR_TAG" "$DEPS_PATH/libstr" "$PREFIX_PATH" "$SANITIZER_FLAGS";

# Search paths for library and test code.
TEST_CODE_SEARCH_PATHS="$PROJECT_PATH/include $PROJECT_PATH/src $PROJECT_PATH/tests";

# Get the list of code files to compile; it leaves out the print program, which
# has its own main().
app_files_to_compile=$(get_files_to_compile "$TEST_CODE_SEARCH_PATHS" print_main.c);

# Compile the test app with the sanitizers, against the prefix. Go to the build
# path first, so the -save-temps files stay inside it.
cd "$BUILD_PATH" || exit;
gcc -O3 -march="$MARCH" -g -fpic -save-temps -Wall -Werror -pedantic-errors -std=c11 $FAMILY_FLAGS $SANITIZER_FLAGS -I"$PREFIX_PATH/include" -o "$BIN_PATH/$APP_NAME" $app_files_to_compile -L"$PREFIX_PATH/lib" -lmatrixmath -lstr;
if [ $? -ne 0 ]; then
  echo "Compile Failed!";
  exit 1;
fi;

# Build the print app, the library's second test program, with the sanitizers.
build_print_app "$PRINT_CODE_FILES" "$BUILD_PATH" "$BIN_PATH" "$PRINT_APP_NAME" "$PREFIX_PATH" "$SANITIZER_FLAGS";

# Go back to where we were before.
cd "$PROJECT_PATH" || exit;

# Run the tests under the sanitizers; any finding fails the job.
export LD_LIBRARY_PATH="$PREFIX_PATH/lib";
"$BIN_PATH/$APP_NAME";
if [ $? -ne 0 ]; then
  echo "The test app failed under the sanitizers!";
  exit 1;
fi;

# Run the print app under the sanitizers and compare its output with the
# expected file; the sanitizers report to standard error, so the output stays clean.
compare_print_output "$BIN_PATH/$PRINT_APP_NAME" "$PRINT_OUTPUT_PATH" "";

# All clear.
echo "The tests passed under AddressSanitizer, UBSan and LeakSanitizer.";

# Clean precompiled header files from the project directories.
clean_project_precompiled_headers "$PROJECT_PATH" > /dev/null;
