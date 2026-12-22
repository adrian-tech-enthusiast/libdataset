#!/bin/bash
#
# @file valgrind.sh
# @brief Builds the dependencies and the test app without the sanitizers, and runs
#        the tests under Valgrind's Memcheck.
#
# This script is the CI Valgrind job of issue #8. It builds the public
# dependencies (libmatrixmath, libstr) from source at their pinned tags, and the
# test app against them, without the sanitizers and for the portable target,
# which is the build Memcheck requires; then it runs the tests under Valgrind's
# Memcheck, and any error fails the job. Everything goes into directories under
# build/, so the script needs no sudo and changes no system file.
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
# - MATRIXMATH_TAG: Pinned tag of libmatrixmath, the one install_from_remote.sh pins.
# - LIBSTR_TAG: Pinned tag of libstr, the one install_from_remote.sh pins.
# - VALGRIND_FLAGS: The Memcheck flags: fail on any error, report every leak kind
#   that counts, and track where uninitialized values come from.
# - PRINT_APP_NAME: Name of the print test app, the library's second test program.
# - PRINT_CODE_FILES: Sources of the print app.
# - PRINT_OUTPUT_PATH: File the print app's output goes to, for the comparison.

# CPU target; Valgrind needs the portable target, so this is the default. A
# caller may export MARCH before running the script. Set before sourcing
# helper.sh, whose default is native.
MARCH=${MARCH:-x86-64-v2};

# Determine the directory of the script.
SCRIPT_DIR=$(dirname "$(readlink -f "$0")");
# Load helper functions.
source "$SCRIPT_DIR/helper.sh";

# Global settings.
BASE_NAME='libdataset';   # Base name for the project.
PROJECT_PATH=$(pwd);   # Root path of the project.
DEPS_PATH="$PROJECT_PATH/build/valgrind/deps";     # Cloned dependency sources.
PREFIX_PATH="$PROJECT_PATH/build/valgrind/prefix"; # Libraries and headers to link.
BUILD_PATH="$PROJECT_PATH/build/valgrind/build";   # Build directory for the app.
BIN_PATH="$PROJECT_PATH/build/valgrind/bin";       # Output directory for the app.
APP_NAME="$BASE_NAME.app";                         # Name of the test app.
MATRIXMATH_TAG='v2.0.0';   # Pinned tag of libmatrixmath (same pin as install_from_remote.sh).
LIBSTR_TAG='v2.1.0';   # Pinned tag of libstr (same pin as install_from_remote.sh).
VALGRIND_FLAGS='--error-exitcode=1 --leak-check=full --errors-for-leak-kinds=definite,indirect --track-origins=yes';   # The Memcheck flags.

# Print test app: the library's second test program, which prints the print
# functions' output for the build to compare with the expected file.
PRINT_APP_NAME="$BASE_NAME.print.app";   # Name of the print test app.
PRINT_CODE_FILES="$PROJECT_PATH/tests/print_main.c $PROJECT_PATH/src/dataset.c";   # Sources of the print app.
PRINT_OUTPUT_PATH="$BUILD_PATH/print_output.txt";   # File the print app's output goes to.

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
build_dependency_library 'libmatrixmath' "$MATRIXMATH_TAG" "$DEPS_PATH/libmatrixmath" "$PREFIX_PATH" "";
build_dependency_library 'libstr' "$LIBSTR_TAG" "$DEPS_PATH/libstr" "$PREFIX_PATH" "";

# Search paths for library and test code.
TEST_CODE_SEARCH_PATHS="$PROJECT_PATH/include $PROJECT_PATH/src $PROJECT_PATH/tests";

# Get the list of code files to compile; it leaves out the print program, which
# has its own main().
app_files_to_compile=$(get_files_to_compile "$TEST_CODE_SEARCH_PATHS" print_main.c);

# Compile the test app for the portable target, against the prefix. Go to the
# build path first, so the -save-temps files stay inside it.
cd "$BUILD_PATH" || exit;
gcc -O3 -march="$MARCH" -g -fpic -save-temps -Wall -Werror -pedantic-errors -std=c11 $FAMILY_FLAGS -I"$PREFIX_PATH/include" -o "$BIN_PATH/$APP_NAME" $app_files_to_compile -L"$PREFIX_PATH/lib" -lmatrixmath -lstr;
if [ $? -ne 0 ]; then
  echo "Compile Failed!";
  exit 1;
fi;

# Build the print app, the library's second test program, for the portable target.
build_print_app "$PRINT_CODE_FILES" "$BUILD_PATH" "$BIN_PATH" "$PRINT_APP_NAME" "$PREFIX_PATH" "";

# Go back to where we were before.
cd "$PROJECT_PATH" || exit;

# Run the tests under Valgrind's Memcheck; any error fails the job.
export LD_LIBRARY_PATH="$PREFIX_PATH/lib";
valgrind $VALGRIND_FLAGS "$BIN_PATH/$APP_NAME";
if [ $? -ne 0 ]; then
  echo "The test app failed under Valgrind's Memcheck!";
  exit 1;
fi;

# Run the print app under Valgrind's Memcheck and compare its output with the
# expected file; Memcheck reports to standard error, so the output stays clean.
compare_print_output "$BIN_PATH/$PRINT_APP_NAME" "$PRINT_OUTPUT_PATH" "$VALGRIND_FLAGS";

# All clear.
echo "The tests passed under Valgrind's Memcheck.";

# Clean precompiled header files from the project directories.
clean_project_precompiled_headers "$PROJECT_PATH" > /dev/null;
