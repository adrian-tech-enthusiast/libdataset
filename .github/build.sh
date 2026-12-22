#!/bin/bash
#
# @file build.sh
# @brief Script to build the main application and create libraries.
#
# This script sets up the environment and builds the main application executable
# and the associated shared and static libraries. It uses helper functions defined
# in helper.sh for various build-related tasks.
#
# @usage
# Run this script from the root of your project:
#   ./build.sh;
#
# Global settings:
# - BASE_NAME: Base name for the project.
# - PROJECT_PATH: Root path of the project.
# - TEST_DEPENDENCIES: Dependencies for tests.
# - LIBRARY_DEPENDENCIES: Dependencies for libraries.
# - LIBRARY_CODE_SEARCH_PATHS: Search paths for library code.
# - TEST_CODE_SEARCH_PATHS: Search paths for test code.
# - BASE_BUILD_PATH: Base build directory.
# - LIBRARY_BUILD_PATH: Build directory for libraries.
# - TEST_BUILD_PATH: Build directory for tests.
# - BIN_PATH: Output directory for binaries.
# - APP_NAME: Name of the main application.
# - PRINT_APP_NAME: Name of the print test app, the library's second test program.
# - PRINT_CODE_FILES: Sources of the print app.
# - PRINT_OUTPUT_PATH: File the print app's output goes to, for the comparison.

# Determine the directory of the script
SCRIPT_DIR=$(dirname "$(readlink -f "$0")");
# Load helper functions
source "$SCRIPT_DIR/helper.sh";

# Global Settings.
BASE_NAME='libdataset';   # Base name for the project.
PROJECT_PATH=$(pwd);   # Root path of the project.

# Dependencies for tests and library (add as needed).
TEST_DEPENDENCIES='-lmatrixmath -lstr';
LIBRARY_DEPENDENCIES='-lmatrixmath -lstr';

# Search paths for library and test code.
LIBRARY_CODE_SEARCH_PATHS="$PROJECT_PATH/include $PROJECT_PATH/src";
TEST_CODE_SEARCH_PATHS="$LIBRARY_CODE_SEARCH_PATHS $PROJECT_PATH/tests";

# Build paths.
BASE_BUILD_PATH="$PROJECT_PATH/build";
LIBRARY_BUILD_PATH="$BASE_BUILD_PATH/library";
TEST_BUILD_PATH="$BASE_BUILD_PATH/test";

# Output paths.
BIN_PATH="$PROJECT_PATH/bin";
APP_NAME="$BASE_NAME.app";

# Print test app: the library's second test program, which prints the print
# functions' output for the build to compare with the expected file.
PRINT_APP_NAME="$BASE_NAME.print.app";   # Name of the print test app.
PRINT_CODE_FILES="$PROJECT_PATH/tests/print_main.c $PROJECT_PATH/src/dataset.c";   # Sources of the print app.
PRINT_OUTPUT_PATH="$BASE_BUILD_PATH/print_output.txt";   # File the print app's output goes to.

# Ensure that library dependencies are installed on the local system.
if ! [ -f /usr/local/lib/libstr.so ] || ! [ -f /usr/local/lib/libmatrixmath.so ]; then
  sudo "$SCRIPT_DIR/install_from_remote.sh";
fi

# Clean up build directory before start the build.
clean_directory "$BASE_BUILD_PATH";

# Build the main app; it leaves out the print program, which has its own main().
app_files_to_compile=$(get_files_to_compile "$TEST_CODE_SEARCH_PATHS" print_main.c);
build_app "$app_files_to_compile" $TEST_BUILD_PATH $APP_NAME "$TEST_DEPENDENCIES" $BIN_PATH;

# Create shared and static libraries.
library_files_to_compile=$(get_files_to_compile "$LIBRARY_CODE_SEARCH_PATHS");
create_libraries "$library_files_to_compile" $LIBRARY_BUILD_PATH $BASE_NAME "$LIBRARY_DEPENDENCIES" $BIN_PATH;

# Build the print app, the library's second test program.
build_print_app "$PRINT_CODE_FILES" $TEST_BUILD_PATH $BIN_PATH $PRINT_APP_NAME "" "";

# Clean precompiled header files from the project directories.
clean_project_precompiled_headers "$PROJECT_PATH" > /dev/null;

# Test the APP execution; a failing test fails the build.
"$BIN_PATH/$APP_NAME";
if [ $? -ne 0 ]; then
  echo "The test app failed!";
  exit 1;
fi;

# Run the print app and compare its output with the expected file.
compare_print_output "$BIN_PATH/$PRINT_APP_NAME" "$PRINT_OUTPUT_PATH" "";
