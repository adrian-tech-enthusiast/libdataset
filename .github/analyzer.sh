#!/bin/bash
#
# @file analyzer.sh
# @brief Builds the dependencies and compiles the test app with gcc's static analyzer.
#
# This script is the CI static analyzer job of issue #8. It builds the public
# dependencies (libmatrixmath, libstr) from source at their pinned tags, then
# compiles the test app, which covers every source file of the library, with
# gcc's static analyzer (-fanalyzer), for the portable target. The build's own
# flags include -Werror, so every analyzer report is an error and the job fails.
# The analyzer reports at compile time, so the job runs no binary. Everything
# goes into directories under build/, so the script needs no sudo and changes no
# system file.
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
# - MATRIXMATH_TAG: Pinned tag of libmatrixmath, the one install_from_remote.sh pins.
# - LIBSTR_TAG: Pinned tag of libstr, the one install_from_remote.sh pins.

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
DEPS_PATH="$PROJECT_PATH/build/analyzer/deps";     # Cloned dependency sources.
PREFIX_PATH="$PROJECT_PATH/build/analyzer/prefix"; # Libraries and headers to link.
BUILD_PATH="$PROJECT_PATH/build/analyzer/build";   # Build directory for the app.
BIN_PATH="$PROJECT_PATH/build/analyzer/bin";       # Output directory for the app.
APP_NAME="$BASE_NAME.app";                         # Name of the test app.
MATRIXMATH_TAG='v2.0.0';   # Pinned tag of libmatrixmath (same pin as install_from_remote.sh).
LIBSTR_TAG='v2.1.0';   # Pinned tag of libstr (same pin as install_from_remote.sh).

# Clean the previous dependency sources and build outputs.
clean_directory "$DEPS_PATH";
clean_directory "$BUILD_PATH";
clean_directory "$BIN_PATH";

# Build the dependencies from source at their pinned tags, without the analyzer.
build_dependency_library 'libmatrixmath' "$MATRIXMATH_TAG" "$DEPS_PATH/libmatrixmath" "$PREFIX_PATH" "";
build_dependency_library 'libstr' "$LIBSTR_TAG" "$DEPS_PATH/libstr" "$PREFIX_PATH" "";

# Search paths for library and test code.
TEST_CODE_SEARCH_PATHS="$PROJECT_PATH/include $PROJECT_PATH/src $PROJECT_PATH/tests";

# Get the list of code files to compile; it leaves out the print program, which
# has its own main() and is a test program, not library code, so the analyzer
# job does not build it. The library sources stay covered through the test app.
app_files_to_compile=$(get_files_to_compile "$TEST_CODE_SEARCH_PATHS" print_main.c);

# Compile the test app with the static analyzer; -Werror turns every analyzer
# report into an error, so the job fails when there is one. The level is -O1,
# not the build's -O3: at -O3 gcc's analyzer misses the leaks on the encode
# paths, while at -O1 it follows them — before #10's fix, the analyzer at -O3
# reported nothing on the encode paths, while at -O0 and -O1 it reported the
# leak. Go to the build path first, so the -save-temps files stay inside it.
cd "$BUILD_PATH" || exit;
gcc -O1 -march="$MARCH" -g -fpic -save-temps -Wall -Werror -pedantic-errors $FAMILY_FLAGS -fanalyzer -I"$PREFIX_PATH/include" -o "$BIN_PATH/$APP_NAME" $app_files_to_compile -L"$PREFIX_PATH/lib" -lmatrixmath -lstr;
if [ $? -ne 0 ]; then
  echo "Analyze Failed! The static analyzer reported errors (or the build did).";
  exit 1;
fi;

# Go back to where we were before.
cd "$PROJECT_PATH" || exit;

# All clear.
echo "The static analyzer reported nothing.";

# Clean precompiled header files from the project directories.
clean_project_precompiled_headers "$PROJECT_PATH" > /dev/null;
