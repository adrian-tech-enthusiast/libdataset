#!/bin/bash
#
# @file helper.sh
# @brief Helper functions for building and managing the project.
#
# This script contains various helper functions that are used for building the project,
# managing build directories, and creating shared and static libraries. These functions
# are meant to be sourced by other scripts, such as build.sh, to facilitate common tasks.
#
# @usage
# Source this script in other bash scripts to use the provided functions:
#   source /path/to/helper.sh;
#
# Variables:
# - MARCH: CPU target passed to gcc's -march flag by the build functions below.
#   Defaults to 'native'; a caller may override it by exporting MARCH before
#   sourcing this file (the release workflow sets 'x86-64-v2' for portable
#   release files).
# - FAMILY_FLAGS: The family's gcc flag set, added to every compile line below
#   (the scripts in this folder that compile the library use it too). It carries
#   -ffp-contract=off, so gcc never fuses a multiply and an add into one
#   instruction (FMA) and the compiler adds no difference between machines, and
#   the warnings are the family's chosen set, one set for the whole family.
#
# Functions provided:
# - get_files_to_compile: Retrieves a list of header and source files to compile.
# - clean_directory: Cleans up a specified directory.
# - build_app: Builds the main application executable.
# - build_print_app: Builds the print test app, the library's second test program.
# - compare_print_output: Runs the print app and compares its output with the expected file.
# - create_libraries: Creates shared and static libraries from source files.
# - build_dependency_library: Builds a dependency from its source at a pinned tag into a local prefix, without sudo.
# - install_library_from_local: Installs shared libraries and header files locally from local source code.
# - install_library_from_remote: Installs shared libraries and header files from a remote GitHub repository.
# - remove_precompiled_headers: Removes precompiled header files from a specified directory.
# - clean_project_precompiled_headers: Cleans precompiled header files from the project directories.
# - ensure_sudo: Ensures the script or function is run with sudo privileges.
# - build_project: Orchestrates the entire build process for the project.

# Settings.
MARCH=${MARCH:-native};   # The gcc -march target; the release workflow sets x86-64-v2.
FAMILY_FLAGS='-Wextra -Werror=return-mismatch -Werror=int-conversion -Werror=implicit-function-declaration -Werror=incompatible-pointer-types -Wconversion -Wdouble-promotion -Wformat=2 -Wformat-overflow=2 -Wformat-truncation=2 -Wwrite-strings -Wcast-qual -Wmissing-prototypes -Wmissing-declarations -Wstrict-prototypes -Wold-style-definition -Wshadow -Wnull-dereference -Wcast-align=strict -Wpointer-arith -Wundef -Wvla -Walloca -Wredundant-decls -Wjump-misses-init -Wlogical-op -Wduplicated-cond -Wduplicated-branches -Winit-self -Warray-bounds=2 -Wshift-overflow=2 -Wstringop-overflow=4 -Wbad-function-cast -Wnested-externs -ffp-contract=off';   # The family's gcc flag set, on top of the base flags every compile line carries; see the Variables note in this file's header.

# Function to get the list of code files to compile.
#
# Arguments:
#   $1 - Space-separated list of directories to search for code files.
#   $2 - Optional name of a source file to leave out of the list; the print
#        program has its own main(), so the unit-test app skips it.
#
# Outputs:
#   Space-separated list of .h and .c files found in the specified directories.
#
# Usage:
#   files_to_compile=$(get_files_to_compile "$SEARCH_PATHS");
#   files_to_compile=$(get_files_to_compile "$SEARCH_PATHS" print_main.c);
get_files_to_compile() {
  # Get the arguments.
  local code_search_paths=$1;
  local exclude_file=$2;
  local header_files=""
  local source_files=""
  # Build the source-file exclusion, only when a file name is given.
  local source_exclude="";
  if [ -n "$exclude_file" ]; then
    source_exclude="! -name $exclude_file";
  fi;
  # Search headers and source files.
  for dir in $code_search_paths; do
    if [ -d "$dir" ]; then
      header_files="$header_files $(find $dir -maxdepth 3 -type f -name "*.h" ! -path '*/\.*' | sort)"
      source_files="$source_files $(find $dir -maxdepth 3 -type f -name "*.c" ! -path '*/\.*' $source_exclude | sort)"
    fi
  done
  # Return the list of files to compile using 'xargs' to clean up the output and remove any extra spaces.
  echo "$header_files $source_files" | xargs;
}

# Function to clean up a directory.
#
# Arguments:
#   $1 - Directory to clean up.
#
# Usage:
#   clean_directory "$DIR_PATH";
clean_directory() {
  local dir=$1;
  rm -rf "$dir" && mkdir -p "$dir";
}

# Function to build the project.
#
# Arguments:
#   $1 - Space-separated list of files to compile.
#   $2 - Path to the build directory.
#   $3 - Name of the application to be created.
#   $4 - Space-separated list of dependencies for the build.
#   $5 - Path to the directory where the binary should be moved.
#
# Usage:
#   build_app "$FILES_TO_COMPILE" "$BUILD_PATH" "$APP_NAME" "$DEPENDENCIES" "$BIN_PATH";
build_app() {
  # Get arguments.
  local files_to_compile=$1;
  local build_path=$2;
  local app_name=$3;
  local dependencies=$4;
  local bin_path=$5;
  local current_path=$(pwd);

  # clean up build and bin folder.
  clean_directory "$build_path";
  clean_directory "$bin_path";

  # Go to the build path.
  cd "$build_path" || exit;

  # Compile the given files.
  gcc -O3 -march="$MARCH" -g -fpic -save-temps -Wall -Werror -pedantic-errors -std=c11 $FAMILY_FLAGS -o "$app_name" $files_to_compile $dependencies;
  if [ $? -ne 0 ]; then
    echo "Compile Failed!";
    exit 1;
  fi

  # Add executable permistions to the build app;
  local app_file="$build_path/$app_name";
  if [ -f "$app_file" ]; then
    chmod +x "$app_file";
  fi

  # Move executables to the bin directory.
  mv $app_name $bin_path || exit;

  # Go back to where we were before.
  cd "$current_path" || exit;
}

# Function to build the print test app.
#
# The print app is the library's second test program: it prints the output of
# the print functions to standard output, and the build compares that output
# with the expected file. This function compiles the print program and the
# library source it prints, with the flags the unit-test app uses, and writes
# the binary straight into the output directory.
#
# Arguments:
#   $1 - Space-separated list of files to compile (the print program and the
#        library source).
#   $2 - Build directory; the -save-temps files stay inside it.
#   $3 - Output directory for the app binary.
#   $4 - Name of the app binary.
#   $5 - Local prefix of the dependency libraries and headers; empty when the
#        dependencies are installed system-wide.
#   $6 - Extra compiler flags (e.g. the sanitizer flags); may be empty.
#
# Usage:
#   build_print_app "$print_files" "$BUILD_PATH" "$BIN_PATH" "$PRINT_APP_NAME" "" "";
build_print_app() {
  # Get arguments.
  local files_to_compile=$1;
  local build_path=$2;
  local bin_path=$3;
  local app_name=$4;
  local prefix_path=$5;
  local extra_flags=$6;
  local current_path=$(pwd);
  # The dependency search flags, only when a prefix is given.
  local include_flag="";
  local library_flag="";
  if [ -n "$prefix_path" ]; then
    include_flag="-I$prefix_path/include";
    library_flag="-L$prefix_path/lib";
  fi;
  # Go to the build path, so the -save-temps files stay inside it.
  cd "$build_path" || exit;
  # Compile the print app with the flags the unit-test app uses; the binary and
  # the -save-temps files land in the build path.
  gcc -O3 -march="$MARCH" -g -fpic -save-temps -Wall -Werror -pedantic-errors -std=c11 $FAMILY_FLAGS $extra_flags $include_flag -o "$app_name" $files_to_compile $library_flag -lmatrixmath -lstr;
  if [ $? -ne 0 ]; then
    echo "Compile Failed! The print app did not compile.";
    exit 1;
  fi;
  # Add executable permissions to the print app.
  local app_file="$build_path/$app_name";
  if [ -f "$app_file" ]; then
    chmod +x "$app_file";
  fi;
  # Move the print app to the output directory.
  mv "$app_name" "$bin_path" || exit;
  # Go back to where we were before.
  cd "$current_path" || exit;
}

# Function to run the print app and compare its output with the expected file.
#
# The function runs the print app, captures its standard output in a file, and
# compares that file with the expected output; any difference, or a non-zero
# exit, fails the check. When Valgrind flags are given, the app runs under
# Valgrind, so the check also covers the print code's memory behaviour.
#
# Arguments:
#   $1 - Path to the print app binary.
#   $2 - Path of the file the app's standard output goes to.
#   $3 - Valgrind flags; empty to run the app directly.
#
# Usage:
#   compare_print_output "$BIN_PATH/$PRINT_APP_NAME" "$PRINT_OUTPUT_PATH" "";
compare_print_output() {
  # Get arguments.
  local app_file=$1;
  local output_file=$2;
  local valgrind_flags=$3;
  local expected_file="$PROJECT_PATH/tests/expected/print.txt";
  local run_status=0;
  # Run the print app, under Valgrind when flags are given, and capture its
  # standard output.
  if [ -n "$valgrind_flags" ]; then
    valgrind $valgrind_flags "$app_file" > "$output_file";
    run_status=$?;
  else
    "$app_file" > "$output_file";
    run_status=$?;
  fi;
  # The app must exit successfully.
  if [ $run_status -ne 0 ]; then
    echo "The print app failed!";
    exit 1;
  fi;
  # Compare the captured output with the expected output.
  cmp "$output_file" "$expected_file";
  if [ $? -ne 0 ]; then
    echo "The print app output does not match the expected output.";
    exit 1;
  fi;
}

# Function to create shared and static libraries.
#
# Arguments:
#   $1 - Space-separated list of files to compile.
#   $2 - Path to the build directory.
#   $3 - Base name of the library to be created.
#   $4 - Space-separated list of dependencies for the build.
#   $5 - Path to the directory where the libraries should be moved.
#
# Usage:
#   create_libraries "$FILES_TO_COMPILE" "$BUILD_PATH" "$LIBRARY_NAME" "$DEPENDENCIES" "$BIN_PATH";
create_libraries() {
  # Get arguments.
  local files_to_compile=$1;
  local build_path=$2;
  local library_name=$3;
  local dependencies=$4;
  local bin_path=$5;
  local current_path=$(pwd);

  # Clean up build folder and previous compiled libraries.
  clean_directory "$build_path";
  rm -rf "$bin_path/$library_name.so";
  rm -rf "$bin_path/$library_name.a";

  # Go to the build path.
  cd "$build_path" || exit;

  # Build the objects for the library.
  gcc -O3 -shared -march="$MARCH" -g -fpic -save-temps -Wall -Werror -pedantic-errors -std=c11 $FAMILY_FLAGS $files_to_compile $dependencies;
  if [ $? -ne 0 ]; then
    echo "Compile Failed!";
    exit 1;
  fi

  # Get the object files to include in the library;
  local obj_files=$(find $build_path -type f -name "*.o" ! -path '*/\.*' | sort);

  # Create single shared library file from the object module(s).
  gcc -shared -Wno-undef -Wl,-soname,$library_name.so -o $library_name.so $obj_files $dependencies -L$build_path;
  if [ $? -ne 0 ]; then
    echo "Compile Failed!";
    exit 1;
  fi

  # Create the static library (archive) from the object files using the ar tool.
  ar rcs "$build_path/$library_name.a" $obj_files;

  # Move executables to the bin directory.
  mv "$build_path/$library_name.so" "$bin_path" || exit;
  mv "$build_path/$library_name.a" "$bin_path" || exit;

  # Go back to where we were before.
  cd "$current_path" || exit;
}

# Function to build a dependency from its source at a pinned tag, into a local prefix.
#
# The sanitizer, Valgrind and analyzer jobs build this library's public dependencies
# from source, so that the checks see inside them, and without sudo, which the
# system-wide install scripts need. The function clones the dependency repository at
# its pinned tag, builds its sources into one shared library, and copies its public
# headers into the prefix.
#
# Arguments:
#   $1 - Name of the dependency repository (e.g. "libstr").
#   $2 - Tag to build (e.g. "v2.0.0").
#   $3 - Directory to clone the source into (it must not exist yet).
#   $4 - Prefix directory; the library goes in "$prefix/lib" and the headers in
#        "$prefix/include".
#   $5 - Extra compiler flags (e.g. the sanitizer flags); may be empty.
#
# Usage:
#   build_dependency_library "libstr" "v2.1.0" "$DEPS_PATH/libstr" "$PREFIX_PATH" "";
build_dependency_library() {
  # Get arguments.
  local repo_name=$1;
  local repo_tag=$2;
  local clone_path=$3;
  local prefix_path=$4;
  local extra_flags=$5;
  local repo_url="https://github.com/adrian-tech-enthusiast/$repo_name.git";

  # Clone the repository at the pinned tag.
  git clone --depth 1 --branch "$repo_tag" "$repo_url" "$clone_path";
  if [ $? -ne 0 ]; then
    echo "Clone Failed! Could not clone $repo_name at $repo_tag.";
    exit 1;
  fi;

  # Create the prefix directories for the library and the headers.
  mkdir -p "$prefix_path/lib" "$prefix_path/include";
  if [ $? -ne 0 ]; then
    echo "Build Failed! Could not create the prefix directories in $prefix_path.";
    exit 1;
  fi;

  # Get the dependency source files. The search is recursive, because a dependency
  # can keep its sources in subdirectories of src (libmatrixmath does).
  local source_files;
  source_files=$(find "$clone_path/src" -type f -name "*.c" | sort);

  # Build the shared library with the extra flags.
  gcc -O3 -march="$MARCH" -g -fpic -shared $extra_flags -Wl,-soname,$repo_name.so -o "$prefix_path/lib/$repo_name.so" $source_files;
  if [ $? -ne 0 ]; then
    echo "Compile Failed! Could not build $repo_name.";
    exit 1;
  fi;

  # Copy the public headers into the prefix.
  local header_files;
  header_files=$(find "$clone_path/include" -maxdepth 1 -type f -name "*.h" | sort);
  cp $header_files "$prefix_path/include/";
  if [ $? -ne 0 ]; then
    echo "Install Failed! Could not copy the $repo_name headers.";
    exit 1;
  fi;
}

# Function to ensure the script is run with sudo.
#
# This function checks if the script is being run with root or sudo privileges.
# If not, it prints an error message and exits the script.
#
# Call this function at the beginning of scripts or functions that require root or sudo privileges.
#
# Usage:
#   ensure_sudo;
ensure_sudo() {
  if [[ $EUID -ne 0 ]]; then
    echo "Error: This script requires root or sudo privileges to install libraries.";
    exit 1;
  fi
}

# Installs shared libraries and header files locally from local source code.
#
# Arguments:
#   $1: Path to the directory containing shared library files (*.so).
#   $2: Path to the directory containing header files (*.h).
#
# Usage:
#   install_library_from_local "/path/to/libraries" "/path/to/headers";
install_library_from_local() {
  # Ensure the script has appropriate privileges.
  ensure_sudo;

  # Get arguments.
  local bin_path="$1"
  local include_path="$2"

  # Check if paths are provided.
  if [[ -z "$bin_path" || -z "$include_path" ]]; then
    echo "Error: Both library and header paths must be provided.";
    exit 1;
  fi

  # Install shared library files to "/usr/local/lib" folder.
  local library_files=$(find "$bin_path" -maxdepth 3 -type f -name "*.so" ! -path '*/\.*' | sort);
  for file in $library_files; do
    # Extract the name of the .so file and print a friendly message.
    library_name=$(basename "$file");
    echo "Installing $library_name library into '/usr/local/lib/'..."
    # Install the library.
    cp "$file" /usr/local/lib/;
    # Check if the file was successfully copied.
    if [[ ! -f "/usr/local/lib/$library_name" ]]; then
      echo "Error: Failed to install $library_name library."
      exit 1
    fi
  done

  # Install header files to /usr/local/include.
  local include_files=$(find "$include_path" -maxdepth 3 -type f -name "*.h" ! -path '*/\.*' | sort);
  for file in $include_files; do
    # Extract the name of the .h file and print a friendly message.
    header_name=$(basename "$file");
    echo "Installing $header_name header into '/usr/local/include/'..."
    cp "$file" /usr/local/include/;
    # Check if the file was successfully copied.
    if [[ ! -f "/usr/local/include/$header_name" ]]; then
      echo "Error: Failed to install $header_name header."
      exit 1
    fi
  done
}

# Function to download and install a shared library and its header file from GitHub.
#
# Arguments:
#   $1: Repository owner (e.g., "adrian-tech-enthusiast").
#   $2: Repository name (e.g., "libstr").
#   $3: Library version (e.g., "v1.0.1").
#   $4: Library name (e.g., "libstr.so").
#   $5: Header file name (e.g., "strutils.h").
#
# Usage:
#   install_library_from_remote "adrian-tech-enthusiast" "libstr" "v1.0.1" "libstr.so" "strutils.h";
install_library_from_remote() {
  # Ensure the script has appropriate privileges.
  ensure_sudo;

  # Get arguments.
  local repo_owner=$1
  local repo_name=$2
  local library_version=$3
  local library_name=$4
  local header_name=$5

  # Check if all required arguments are provided.
  if [[ -z "$repo_owner" || -z "$repo_name" || -z "$library_version" || -z "$library_name" || -z "$header_name" ]]; then
    echo "Error: Missing arguments. All arguments must be provided."
    echo "Usage: install_library_from_remote <repo_owner> <repo_name> <library_version> <library_name> <header_name>"
    exit 1
  fi

  # Build paths URLs an Paths variables.
  local lib_url="https://github.com/$repo_owner/$repo_name/releases/download/$library_version/$library_name";
  local header_url="https://raw.githubusercontent.com/$repo_owner/$repo_name/$library_version/include/$header_name";
  local lib_dest_path="/usr/local/lib";
  local header_dest_path="/usr/local/include";
  local temp_lib_path="/tmp/$library_name";
  local temp_header_path="/tmp/$header_name";

  # Download the shared library.
  echo "Downloading $library_name";
  if curl -L -f "$lib_url" -o "$temp_lib_path"; then
    mv "$temp_lib_path" "$lib_dest_path";
  else
    echo "Error: Failed to download $library_name";
    rm -f "$temp_lib_path";
    exit 1;
  fi

  # Download the header file.
  echo "Downloading $header_name";
  if curl -L -f "$header_url" -o "$temp_header_path"; then
    mv "$temp_header_path" "$header_dest_path";
  else
    echo "Error: Failed to download $header_name";
    rm -f "$temp_header_path";
    exit 1;
  fi
  # Cler the loader cache.
  ldconfig;
  ldconfig -p | grep "${library_name%.so}";
  # Cleanup temporary files.
  rm -f "$temp_lib_path" "$temp_header_path";
}

# Function to remove precompiled header files from a specified directory.
#
# Arguments:
#   $1: Path to the directory to clean.
#
# Usage:
#   remove_precompiled_headers "/path/to/directory";
remove_precompiled_headers() {
   # Get arguments.
   local dir_path="$1";

   # Ger the list of precompiled header files to remove.
   local precompiled_files=$(find "$dir_path" -maxdepth 3 -type f -name "*.h.gch" ! -path '*/\.*' | sort);

   # Remove precompiled header files.
   for file in $precompiled_files; do
     local precompiled_file_name=$(basename "$file");
     echo "Removing precompiled header file $precompiled_file_name from $dir_path...";
     rm -rf "$file";
   done
}

# Function to clean precompiled header files from the project directories.
#
# Arguments:
#   $1: Path to the root of the project.
#
# Usage:
#   clean_project_precompiled_headers "/path/to/project";
clean_project_precompiled_headers() {
  # Get arguments.
  local project_path=$1;

  # Validate the project path argument.
  if [[ -z "$project_path" ]]; then
    echo "Error: Project path must be provided.";
    exit 1;
  fi

  # Remove precompiled header files from specified directories.
  remove_precompiled_headers "$project_path/src";
  remove_precompiled_headers "$project_path/include";
  remove_precompiled_headers "$project_path/tests";
}

# Function to build the project.
#
# Arguments:
#   $1: Base name for the project.
#   $2: Root path of the project.
#   $3: Dependencies for tests.
#   $4: Dependencies for libraries.
#   $5: The project namespace.
#
# Usage:
#   build_project "project_base_name" "/path/to/project" "test_dependencies" "library_dependencies" "namespace";
build_project() {
  # Get arguments.
  local base_name="$1"; # Base name for the project.
  local project_path="$2"; # Root path of the project.
  local test_dependencies="$3"; # Dependencies for tests.
  local library_dependencies="$4"; # Dependencies for libraries.
  local project_namespace="$5"; # The project namespace.

  # Search paths for library and test code.
  local library_code_search_paths="$project_path/include $project_path/src/$project_namespace";
  local test_code_search_paths="$library_code_search_paths $project_path/tests/$project_namespace";

  # Build paths.
  local base_build_path="$project_path/build/$project_namespace";
  local library_build_path="$base_build_path/library";
  local test_build_path="$base_build_path/test";

  # Output paths.
  local bin_path="$project_path/bin";
  local app_name="$base_name.app";

  # Clean up build directory before start the build.
  clean_directory "$base_build_path";

  # Build the main app.
  local app_files_to_compile;
  app_files_to_compile=$(get_files_to_compile "$test_code_search_paths");
  build_app "$app_files_to_compile" $test_build_path $app_name "$test_dependencies" $bin_path;

  # Create shared and static libraries.
  local library_files_to_compile;
  library_files_to_compile=$(get_files_to_compile "$library_code_search_paths");
  create_libraries "$library_files_to_compile" $library_build_path $base_name "$library_dependencies" $bin_path;

  # Clean precompiled header files from the project directories.
  clean_project_precompiled_headers "$project_path" > /dev/null;

  # Test the APP execution.
  "$bin_path/$app_name";
}

# Function to debug the project executable.
#
# This function runs the specified project executable through `gdb` (GNU Debugger),
# providing a stack trace to assist in debugging. It assumes the executable has been
# built and is located in the specified binary path. If the executable does not exist,
# the function suggests building the project first.
#
# Arguments:
#   $1: Base name for the project.
#       This is used to construct the name of the application executable (e.g., "project_base_name.app").
#   $2: Root path of the project.
#       This is used to locate the binary path where the executable resides.
#
# Usage:
#   debug_project "project_base_name" "/path/to/project";
debug_project() {
  # Validate arguments.
  if [ "$#" -ne 2 ]; then
    echo "Error: Invalid number of arguments.";
    echo "Usage: debug_project <base_name> <project_path>";
    exit 1;
  fi

  # Get arguments.
  local base_name="$1"; # Base name for the project.
  local project_path="$2"; # Root path of the project.
  local bin_path="$project_path/bin"; # Path to the directory containing the executable.
  local app_name="$base_name.app"; # Name of the application executable.

  # Validate the project path.
  if [ ! -d "$project_path" ]; then
    echo "Error: Project path '$project_path' does not exist.";
    exit 1;
  fi

  # Check if the executable exists.
  local executable="$bin_path/$app_name";
  if [ ! -f "$executable" ]; then
    echo "Error: Executable '$executable' not found.";
    echo "Please build the project first by running the script '.github/build.sh'.";
    exit 1;
  fi

  # Run the executable through gdb, print the stack trace and then quit.
  # gdb flags used:
  # 1. --quiet: Suppresses unnecessary output from gdb.
  # 2. -ex 'set confirm off': Disables confirmation prompts in gdb.
  # 3. -ex run: Runs the executable.
  # 4. -ex backtrace: Prints a stack trace of the current execution.
  # 5. -ex quit: Quits gdb after printing the stack trace.
  gdb --quiet -ex 'set confirm off' -ex 'run' -ex 'backtrace' -ex 'quit' "$executable";
}
