#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <strutils.h>
#include <matrixmath.h>
#include "../include/dataset.h"
#include "dataset_unit_tests.h"

// The separator line dataset_print() writes above and below the rows.
#define PRINT_SEPARATOR "-----------------------------------------------"

// The message the entry print functions write when they get no entry.
#define INVALID_ENTRY_MESSAGE "Invalid data entry.\n"

// The message dataset_print() writes when it gets no dataset.
#define NULL_DATASET_MESSAGE "Dataset is NULL.\n"

// The descriptor of the real standard output, saved while the output is
// captured; -1 while no capture runs.
static int saved_stdout_descriptor = -1;
// The temporary file the captured output is written into; NULL while no
// capture runs.
static FILE *stdout_capture_file = NULL;

/**
 * Redirect standard output into a temporary file, so the next prints are
 * captured instead of shown.
 *
 * The real standard output descriptor is saved; end_stdout_capture() restores
 * it and reads the captured text back. Call it only while no capture runs.
 *
 * @return int
 *   Returns EXIT_SUCCESS when the output is captured, otherwise
 *   EXIT_FAILURE.
 */
static int begin_stdout_capture(void) {
  // Flush what is already buffered, so the capture holds the next prints only.
  fflush(stdout);
  // Save the real standard output, to restore it after the capture.
  saved_stdout_descriptor = dup(STDOUT_FILENO);
  if (saved_stdout_descriptor == -1) {
    return EXIT_FAILURE;
  }
  // Create the temporary file the captured prints go into.
  stdout_capture_file = tmpfile();
  if (stdout_capture_file == NULL) {
    close(saved_stdout_descriptor);
    saved_stdout_descriptor = -1;
    return EXIT_FAILURE;
  }
  // Point standard output at the temporary file.
  int capture_file_descriptor = fileno(stdout_capture_file);
  if (dup2(capture_file_descriptor, STDOUT_FILENO) == -1) {
    fclose(stdout_capture_file);
    stdout_capture_file = NULL;
    close(saved_stdout_descriptor);
    saved_stdout_descriptor = -1;
    return EXIT_FAILURE;
  }
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Restore standard output and return the text captured since
 * begin_stdout_capture().
 *
 * @param char **captured_text
 *   On success, points to the captured text in a heap block; the caller frees
 *   it with free(). The helper sets it to NULL on failure.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, otherwise EXIT_FAILURE.
 */
static int end_stdout_capture(char **captured_text) {
  *captured_text = NULL;
  // Flush the captured prints into the temporary file.
  fflush(stdout);
  // Restore the real standard output.
  if (dup2(saved_stdout_descriptor, STDOUT_FILENO) == -1) {
    close(saved_stdout_descriptor);
    saved_stdout_descriptor = -1;
    fclose(stdout_capture_file);
    stdout_capture_file = NULL;
    return EXIT_FAILURE;
  }
  close(saved_stdout_descriptor);
  saved_stdout_descriptor = -1;
  // Measure the captured size: the writes through the saved descriptor moved
  // the shared file offset to the end of the captured text.
  long captured_size = ftell(stdout_capture_file);
  if (captured_size < 0) {
    fclose(stdout_capture_file);
    stdout_capture_file = NULL;
    return EXIT_FAILURE;
  }
  // Go to the start of the temporary file to read the text back.
  if (fseek(stdout_capture_file, 0, SEEK_SET) != 0) {
    fclose(stdout_capture_file);
    stdout_capture_file = NULL;
    return EXIT_FAILURE;
  }
  // Read the captured text into a heap block, with its NUL terminator.
  char *text = malloc((size_t)captured_size + 1);
  if (text == NULL) {
    fclose(stdout_capture_file);
    stdout_capture_file = NULL;
    return EXIT_FAILURE;
  }
  size_t read_size = fread(text, 1, (size_t)captured_size, stdout_capture_file);
  text[read_size] = '\0';
  // Close the temporary file; the close removes it.
  fclose(stdout_capture_file);
  stdout_capture_file = NULL;
  // Hand the captured text to the caller.
  *captured_text = text;
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Capture the text one of the entry print functions writes for an entry.
 *
 * @param void (*print_function)(struct data_entry *)
 *   The print function to run.
 * @param struct data_entry *entry
 *   The entry the function prints.
 * @param char **printed_text
 *   On success, the captured text in a heap block the caller frees; the
 *   helper sets it to NULL on failure.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, otherwise EXIT_FAILURE.
 */
static int capture_entry_print(void (*print_function)(struct data_entry *), struct data_entry *entry, char **printed_text) {
  *printed_text = NULL;
  // Capture the output the function writes.
  if (begin_stdout_capture() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  print_function(entry);
  // Restore the output and read the captured text.
  return end_stdout_capture(printed_text);
}

/**
 * Capture the text data_entries_print() writes for a collection.
 *
 * @param struct data_entries *entries
 *   The collection the function prints.
 * @param void (*print_entry)(struct data_entry *)
 *   The print function data_entries_print() runs for each entry.
 * @param char **printed_text
 *   On success, the captured text in a heap block the caller frees; the
 *   helper sets it to NULL on failure.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, otherwise EXIT_FAILURE.
 */
static int capture_entries_print(struct data_entries *entries, void (*print_entry)(struct data_entry *), char **printed_text) {
  *printed_text = NULL;
  // Capture the output the function writes.
  if (begin_stdout_capture() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  data_entries_print(entries, print_entry);
  // Restore the output and read the captured text.
  return end_stdout_capture(printed_text);
}

/**
 * Capture the text dataset_print() writes for a dataset.
 *
 * @param struct dataset *data
 *   The dataset the function prints.
 * @param void (*print_entry)(struct data_entry *)
 *   The print function dataset_print() runs for each entry.
 * @param char **printed_text
 *   On success, the captured text in a heap block the caller frees; the
 *   helper sets it to NULL on failure.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, otherwise EXIT_FAILURE.
 */
static int capture_dataset_print(struct dataset *data, void (*print_entry)(struct data_entry *), char **printed_text) {
  *printed_text = NULL;
  // Capture the output the function writes.
  if (begin_stdout_capture() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  dataset_print(data, print_entry);
  // Restore the output and read the captured text.
  return end_stdout_capture(printed_text);
}

/**
 * Compare the text a print function wrote with the expected text, print the
 * result of the case, and free the captured text.
 *
 * @param const char *case_name
 *   The case being checked, for the messages.
 * @param char *printed_text
 *   The text the function wrote, in a heap block; this function frees it.
 * @param const char *expected_text
 *   The text the function must have written.
 *
 * @return int
 *   Returns EXIT_SUCCESS when the text matches, otherwise EXIT_FAILURE.
 */
static int check_printed_text(const char *case_name, char *printed_text, const char *expected_text) {
  if (printed_text == NULL) {
    printf("[Failed] %s failed: the captured text could not be read.\n", case_name);
    return EXIT_FAILURE;
  }
  if (strcmp(printed_text, expected_text) != 0) {
    printf("[Failed] %s failed: expected '%s', got '%s'.\n", case_name, expected_text, printed_text);
    free(printed_text);
    return EXIT_FAILURE;
  }
  printf("[Passed] %s prints '%s'.\n", case_name, expected_text);
  free(printed_text);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Capture the text a print function writes for an entry, and check it against
 * the expected text.
 *
 * @param void (*print_function)(struct data_entry *)
 *   The print function to run.
 * @param struct data_entry *entry
 *   The entry the function prints; it may be NULL.
 * @param const char *case_name
 *   The name of the case being checked, for the messages.
 * @param const char *expected_text
 *   The text the function must have written.
 *
 * @return int
 *   Returns EXIT_SUCCESS when the text matches, otherwise EXIT_FAILURE.
 */
static int check_entry_print(void (*print_function)(struct data_entry *), struct data_entry *entry, const char *case_name, const char *expected_text) {
  char *printed_text = NULL;
  // Capture the output the function writes.
  if (capture_entry_print(print_function, entry, &printed_text) == EXIT_FAILURE) {
    printf("[Failed] %s: the printed text could not be captured.\n", case_name);
    return EXIT_FAILURE;
  }
  // Check the captured text against the expected text.
  return check_printed_text(case_name, printed_text, expected_text);
}

/**
 * Create a test row with integer entries.
 *
 * The row holds the values of input_values as its input entries and
 * output_value as its one output entry.
 *
 * @param const int *input_values
 *   The input values of the row; the row copies them.
 * @param int input_count
 *   The number of input values; at least 1.
 * @param int output_value
 *   The output value of the row.
 *
 * @return struct data_row*
 *   The new row, or NULL on failure. The caller destroys it with
 *   data_row_destroy(), or gives it to a dataset with dataset_append_row().
 */
static struct data_row *create_test_row(const int *input_values, int input_count, int output_value) {
  // Create the row.
  struct data_row *row = data_row_create();
  if (row == NULL) {
    return NULL;
  }
  // Create the input entries.
  row->inputs = data_entries_create(input_count);
  if (row->inputs == NULL) {
    data_row_destroy(row);
    return NULL;
  }
  for (int i = 0; i < input_count; i++) {
    row->inputs->entries[i] = data_entry_create_int(input_values[i]);
    if (row->inputs->entries[i] == NULL) {
      data_row_destroy(row);
      return NULL;
    }
  }
  // Create the output entry.
  row->outputs = data_entries_create(1);
  if (row->outputs == NULL) {
    data_row_destroy(row);
    return NULL;
  }
  row->outputs->entries[0] = data_entry_create_int(output_value);
  if (row->outputs->entries[0] == NULL) {
    data_row_destroy(row);
    return NULL;
  }
  // Return the new row.
  return row;
}

/**
 * Create a test dataset with one row of integer entries.
 *
 * The row comes from create_test_row(), and the helper appends it to the new
 * dataset with dataset_append_row().
 *
 * @param const int *input_values
 *   The input values of the row; the row copies them.
 * @param int input_count
 *   The number of input values; at least 1.
 * @param int output_value
 *   The output value of the row.
 *
 * @return struct dataset*
 *   The new dataset with the row appended, or NULL on failure. The caller
 *   destroys it with dataset_destroy().
 */
static struct dataset *create_test_dataset(const int *input_values, int input_count, int output_value) {
  // Create the dataset.
  struct dataset *data = dataset_create();
  if (data == NULL) {
    return NULL;
  }
  // Create the row and append it.
  struct data_row *row = create_test_row(input_values, input_count, output_value);
  if (row == NULL) {
    dataset_destroy(data);
    return NULL;
  }
  if (dataset_append_row(data, row) != 0) {
    data_row_destroy(row);
    dataset_destroy(data);
    return NULL;
  }
  // Return the new dataset.
  return data;
}

/**
 * Create a test row with string entries.
 *
 * The row holds the strings of input_values as its input entries and
 * output_value as its one output entry; each string goes to the heap as a
 * copy, because the data entries take it over and free it on destroy.
 *
 * @param const char *const *input_values
 *   The input strings of the row.
 * @param int input_count
 *   The number of input strings; at least 1.
 * @param const char *output_value
 *   The output string of the row.
 *
 * @return struct data_row*
 *   The new row, or NULL on failure. The caller destroys it with
 *   data_row_destroy(), or gives it to a dataset with dataset_append_row().
 */
static struct data_row *create_test_string_row(const char *const *input_values, int input_count, const char *output_value) {
  // Create the row.
  struct data_row *row = data_row_create();
  if (row == NULL) {
    return NULL;
  }
  // Create the input entries, one heap copy of each string.
  row->inputs = data_entries_create(input_count);
  if (row->inputs == NULL) {
    data_row_destroy(row);
    return NULL;
  }
  for (int i = 0; i < input_count; i++) {
    char *string_copy = st_copy_string(input_values[i]);
    if (string_copy == NULL) {
      data_row_destroy(row);
      return NULL;
    }
    row->inputs->entries[i] = data_entry_create(string_copy);
    if (row->inputs->entries[i] == NULL) {
      free(string_copy);
      data_row_destroy(row);
      return NULL;
    }
  }
  // Create the output entry, a heap copy of the output string.
  row->outputs = data_entries_create(1);
  if (row->outputs == NULL) {
    data_row_destroy(row);
    return NULL;
  }
  char *output_copy = st_copy_string(output_value);
  if (output_copy == NULL) {
    data_row_destroy(row);
    return NULL;
  }
  row->outputs->entries[0] = data_entry_create(output_copy);
  if (row->outputs->entries[0] == NULL) {
    free(output_copy);
    data_row_destroy(row);
    return NULL;
  }
  // Return the new row.
  return row;
}

/**
 * Create a test dataset with one row of string entries.
 *
 * The row comes from create_test_string_row(), and the helper appends it to
 * the new dataset with dataset_append_row().
 *
 * @param const char *const *input_values
 *   The input strings of the row.
 * @param int input_count
 *   The number of input strings; at least 1.
 * @param const char *output_value
 *   The output string of the row.
 *
 * @return struct dataset*
 *   The new dataset with the row appended, or NULL on failure. The caller
 *   destroys it with dataset_destroy().
 */
static struct dataset *create_test_string_dataset(const char *const *input_values, int input_count, const char *output_value) {
  // Create the dataset.
  struct dataset *data = dataset_create();
  if (data == NULL) {
    return NULL;
  }
  // Create the row and append it.
  struct data_row *row = create_test_string_row(input_values, input_count, output_value);
  if (row == NULL) {
    dataset_destroy(data);
    return NULL;
  }
  // Append the row to the dataset.
  if (dataset_append_row(data, row) != 0) {
    data_row_destroy(row);
    dataset_destroy(data);
    return NULL;
  }
  // Return the new dataset.
  return data;
}

/**
 * Encode an integer data entry into a copy with one added to its value.
 *
 * The dataset_encode() test uses this encoder: it stands for any caller's
 * encoding function, so the test checks that dataset_encode() transforms every
 * entry with the function it was given.
 *
 * @param struct data_entry *entry
 *   The entry to encode; it holds an integer value.
 * @param char *tokens
 *   Unused by this encoder.
 * @param int tokens_size
 *   Unused by this encoder.
 *
 * @return struct data_entries*
 *   The encoded entry in a new collection, or NULL on failure.
 */
static struct data_entries *encode_entry_add_one(struct data_entry *entry, char *tokens, int tokens_size) {
  // This encoder needs neither the tokens nor their size.
  (void)tokens;
  (void)tokens_size;
  // Check the entry, as the library's encoders do.
  if (entry == NULL || entry->data == NULL) {
    return NULL;
  }
  // Read the integer value the entry holds.
  int value = *(int *)entry->data;
  // Create the collection for the encoded entry.
  struct data_entries *encoded_entries = data_entries_create(1);
  if (encoded_entries == NULL) {
    return NULL;
  }
  // Add the encoded entry: the value with one added to it.
  encoded_entries->entries[0] = data_entry_create_int(value + 1);
  if (encoded_entries->entries[0] == NULL) {
    data_entries_destroy(encoded_entries);
    return NULL;
  }
  // Return the encoded collection.
  return encoded_entries;
}

/**
 * Test data_entry_create().
 *
 * Each case stores a heap integer in a new entry: the entry must be created
 * and must hold the value's pointer. The test destroys every entry; the
 * sanitizer and Valgrind runs check the frees.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_data_entry_create_unit_tests() {
  // Show friendly message.
  printf("------------------- data_entry_create(x) -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // The values to store, one row per case: zero, a positive value and a
  // negative value.
  const int case_values[] = {0, 42, -7};
  // Calculate the number of cases to test.
  int num_cases = sizeof(case_values) / sizeof(case_values[0]);
  for (int i = 0; i < num_cases; i++) {
    // Allocate the value on the heap: the entry takes it over and frees it on
    // destroy, so the test must not give it a value on the stack.
    int *value = malloc(sizeof(int));
    if (value == NULL) {
      printf("[Failed] data_entry_create(): the test value could not be allocated.\n");
      exit_status = EXIT_FAILURE;
      continue;
    }
    *value = case_values[i];
    // Create the entry over the value.
    struct data_entry *entry = data_entry_create(value);
    if (entry == NULL) {
      printf("[Failed] data_entry_create(%d) failed: the entry could not be created.\n", case_values[i]);
      free(value);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // The entry must hold the value's pointer.
    if (entry->data != value) {
      printf("[Failed] data_entry_create(%d) failed: the entry does not hold the value's pointer.\n", case_values[i]);
      data_entry_destroy(entry);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // Print success message.
    printf("[Passed] data_entry_create(%d) holds the value's pointer.\n", case_values[i]);
    // Destroy the entry; it frees the value and the entry.
    data_entry_destroy(entry);
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Test data_entry_create_int().
 *
 * Each case stores an integer in a new entry: the entry must be created and
 * must hold the value. The test destroys every entry; the sanitizer and
 * Valgrind runs check the frees.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_data_entry_create_int_unit_tests() {
  // Show friendly message.
  printf("------------------- data_entry_create_int(x) -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // The values to store, one row per case: zero, a positive value and a
  // negative value.
  const int case_values[] = {0, 42, -7};
  // Calculate the number of cases to test.
  int num_cases = sizeof(case_values) / sizeof(case_values[0]);
  for (int i = 0; i < num_cases; i++) {
    // Create the entry over the value.
    struct data_entry *entry = data_entry_create_int(case_values[i]);
    if (entry == NULL) {
      printf("[Failed] data_entry_create_int(%d) failed: the entry could not be created.\n", case_values[i]);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // The entry must hold a value.
    if (entry->data == NULL) {
      printf("[Failed] data_entry_create_int(%d) failed: the entry holds no value.\n", case_values[i]);
      data_entry_destroy(entry);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // Read the stored value and check it.
    int stored_value = *(int *)entry->data;
    if (stored_value != case_values[i]) {
      printf("[Failed] data_entry_create_int(%d) failed: expected %d, got %d.\n", case_values[i], case_values[i], stored_value);
      data_entry_destroy(entry);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // Print success message.
    printf("[Passed] data_entry_create_int(%d) holds %d.\n", case_values[i], stored_value);
    // Destroy the entry; it frees the value and the entry.
    data_entry_destroy(entry);
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Test data_entry_destroy().
 *
 * The destroy must return on a NULL entry, and it must free an entry created
 * both from an integer and over a heap value; the sanitizer and Valgrind runs
 * check the frees.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_data_entry_destroy_unit_tests() {
  // Show friendly message.
  printf("------------------- data_entry_destroy(x) -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // A NULL entry: the destroy must return without failing.
  data_entry_destroy(NULL);
  printf("[Passed] data_entry_destroy(NULL) returns.\n");
  // An entry created from an integer: the destroy frees the value and the
  // entry.
  struct data_entry *int_entry = data_entry_create_int(42);
  if (int_entry == NULL) {
    printf("[Failed] data_entry_destroy(): the test entry could not be created.\n");
    exit_status = EXIT_FAILURE;
  } else {
    data_entry_destroy(int_entry);
    printf("[Passed] data_entry_destroy() destroys the entry and its value.\n");
  }
  // An entry created over a heap value: the same check for the other create.
  int *value = malloc(sizeof(int));
  if (value == NULL) {
    printf("[Failed] data_entry_destroy(): the test value could not be allocated.\n");
    exit_status = EXIT_FAILURE;
  }
  struct data_entry *value_entry = NULL;
  if (value != NULL) {
    *value = 7;
    value_entry = data_entry_create(value);
    if (value_entry == NULL) {
      printf("[Failed] data_entry_destroy(): the test entry could not be created.\n");
      free(value);
      exit_status = EXIT_FAILURE;
    }
  }
  if (value_entry != NULL) {
    data_entry_destroy(value_entry);
    printf("[Passed] data_entry_destroy() destroys the entry and the value it took over.\n");
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Test data_entries_create().
 *
 * Each case creates a collection of a size: it must be created, hold the
 * requested size and its entries array, and every entry pointer must start at
 * NULL, so a partial destroy is safe. Size 0 is not tested: the header does
 * not document it, and malloc(0)'s result is implementation-defined.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_data_entries_create_unit_tests() {
  // Show friendly message.
  printf("------------------- data_entries_create(x) -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // The sizes to create, one row per case: the smallest size and two typical
  // sizes.
  const int case_sizes[] = {1, 3, 5};
  // Calculate the number of cases to test.
  int num_cases = sizeof(case_sizes) / sizeof(case_sizes[0]);
  for (int i = 0; i < num_cases; i++) {
    const int size = case_sizes[i];
    // Create the collection.
    struct data_entries *entries = data_entries_create(size);
    if (entries == NULL) {
      printf("[Failed] data_entries_create(%d) failed: the collection could not be created.\n", size);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // The collection must hold the requested size and its entries array.
    if (entries->size != size || entries->entries == NULL) {
      printf("[Failed] data_entries_create(%d) failed: the size or the entries array is wrong.\n", size);
      data_entries_destroy(entries);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // Every entry pointer must start at NULL.
    int all_null = 1;
    for (int j = 0; j < size; j++) {
      if (entries->entries[j] != NULL) {
        all_null = 0;
      }
    }
    if (all_null == 0) {
      printf("[Failed] data_entries_create(%d) failed: the entry pointers do not start at NULL.\n", size);
      data_entries_destroy(entries);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // Print success message.
    printf("[Passed] data_entries_create(%d) holds %d NULL entry pointers.\n", size, size);
    // Destroy the collection.
    data_entries_destroy(entries);
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Test data_entries_destroy().
 *
 * The destroy must return on a NULL collection, and it must free a collection
 * that holds entries and a NULL slot; the sanitizer and Valgrind runs check
 * the frees.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_data_entries_destroy_unit_tests() {
  // Show friendly message.
  printf("------------------- data_entries_destroy(x) -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // A NULL collection: the destroy must return without failing.
  data_entries_destroy(NULL);
  printf("[Passed] data_entries_destroy(NULL) returns.\n");
  // A collection with entries and a NULL slot: the destroy frees the entries
  // it holds and skips the NULL slot.
  struct data_entries *entries = data_entries_create(3);
  if (entries == NULL) {
    printf("[Failed] data_entries_destroy(): the test collection could not be created.\n");
    exit_status = EXIT_FAILURE;
  } else {
    // Fill the first and the last slot; the middle slot stays NULL.
    entries->entries[0] = data_entry_create_int(1);
    entries->entries[2] = data_entry_create_int(3);
    if (entries->entries[0] == NULL || entries->entries[2] == NULL) {
      printf("[Failed] data_entries_destroy(): the test entries could not be created.\n");
      // Free what was created; the destroy skips the NULL slots.
      data_entries_destroy(entries);
      exit_status = EXIT_FAILURE;
    } else {
      data_entries_destroy(entries);
      printf("[Passed] data_entries_destroy() frees the collection and its entries.\n");
    }
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Check whether a data row holds entries or links.
 *
 * @param struct data_row *row
 *   The row to check.
 *
 * @return int
 *   Returns 1 if the row holds any entry collection or any link, otherwise 0.
 */
static int data_row_has_entries_or_links(struct data_row *row) {
  if (row->inputs != NULL || row->outputs != NULL || row->previous != NULL || row->next != NULL) {
    return 1;
  }
  return 0;
}

/**
 * Test data_row_create().
 *
 * The row must be created and must start empty: no entries and no links.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_data_row_create_unit_tests() {
  // Show friendly message.
  printf("------------------- data_row_create() -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // Create the row.
  struct data_row *row = data_row_create();
  if (row == NULL) {
    printf("[Failed] data_row_create() failed: the row could not be created.\n");
    exit_status = EXIT_FAILURE;
  } else {
    // A new row must hold no entries and no links.
    if (data_row_has_entries_or_links(row)) {
      printf("[Failed] data_row_create() failed: the new row does not start empty.\n");
      exit_status = EXIT_FAILURE;
    } else {
      printf("[Passed] data_row_create() creates a row with no entries and no links.\n");
    }
    // Destroy the row.
    data_row_destroy(row);
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Test data_row_destroy().
 *
 * The destroy must return on a NULL row, and it must free a fresh row and a
 * row with entries; the sanitizer and Valgrind runs check the frees.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_data_row_destroy_unit_tests() {
  // Show friendly message.
  printf("------------------- data_row_destroy(x) -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // A NULL row: the destroy must return without failing.
  data_row_destroy(NULL);
  printf("[Passed] data_row_destroy(NULL) returns.\n");
  // A fresh row: the destroy frees the row.
  struct data_row *row = data_row_create();
  if (row == NULL) {
    printf("[Failed] data_row_destroy(): the test row could not be created.\n");
    exit_status = EXIT_FAILURE;
  } else {
    data_row_destroy(row);
    printf("[Passed] data_row_destroy() frees the row.\n");
  }
  // A row with entries: the destroy frees the entries too.
  const int row_inputs[] = {1, 2};
  row = create_test_row(row_inputs, 2, 3);
  if (row == NULL) {
    printf("[Failed] data_row_destroy(): the test row could not be created.\n");
    exit_status = EXIT_FAILURE;
  } else {
    data_row_destroy(row);
    printf("[Passed] data_row_destroy() frees the row and its entries.\n");
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Test dataset_create().
 *
 * The dataset must be created and must start empty: size 0, no first row and
 * no last row.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_dataset_create_unit_tests() {
  // Show friendly message.
  printf("------------------- dataset_create() -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // Create the dataset.
  struct dataset *data = dataset_create();
  if (data == NULL) {
    printf("[Failed] dataset_create() failed: the dataset could not be created.\n");
    exit_status = EXIT_FAILURE;
  } else {
    // A new dataset must hold no rows and no row pointers.
    if (data->size != 0 || data->iterator != NULL || data->last != NULL) {
      printf("[Failed] dataset_create() failed: the new dataset does not start empty.\n");
      exit_status = EXIT_FAILURE;
    } else {
      printf("[Passed] dataset_create() creates an empty dataset.\n");
    }
    // Destroy the dataset.
    dataset_destroy(data);
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Test dataset_destroy().
 *
 * The destroy must return on a NULL dataset, and it must free an empty
 * dataset and a dataset with a row; the sanitizer and Valgrind runs check the
 * frees.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_dataset_destroy_unit_tests() {
  // Show friendly message.
  printf("------------------- dataset_destroy(x) -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // A NULL dataset: the destroy must return without failing.
  dataset_destroy(NULL);
  printf("[Passed] dataset_destroy(NULL) returns.\n");
  // An empty dataset: the destroy frees the dataset.
  struct dataset *data = dataset_create();
  if (data == NULL) {
    printf("[Failed] dataset_destroy(): the test dataset could not be created.\n");
    exit_status = EXIT_FAILURE;
  } else {
    dataset_destroy(data);
    printf("[Passed] dataset_destroy() frees the empty dataset.\n");
  }
  // A dataset with a row: the destroy frees the row and its entries.
  const int row_inputs[] = {1, 2};
  data = create_test_dataset(row_inputs, 2, 3);
  if (data == NULL) {
    printf("[Failed] dataset_destroy(): the test dataset could not be created.\n");
    exit_status = EXIT_FAILURE;
  } else {
    dataset_destroy(data);
    printf("[Passed] dataset_destroy() frees the dataset, its rows and their entries.\n");
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Check that dataset_append_row() rejects a NULL dataset or a NULL row.
 *
 * Each call must return -1 and change nothing.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all the checks pass, otherwise EXIT_FAILURE.
 */
static int check_append_row_rejects_null() {
  // The exit status of the checks below.
  int exit_status = EXIT_SUCCESS;
  // A NULL dataset with a NULL row.
  if (dataset_append_row(NULL, NULL) != -1) {
    printf("[Failed] dataset_append_row(NULL, NULL) failed: expected -1.\n");
    exit_status = EXIT_FAILURE;
  } else {
    printf("[Passed] dataset_append_row(NULL, NULL) is -1.\n");
  }
  // A NULL dataset with a row.
  struct data_row *row = data_row_create();
  if (row == NULL) {
    printf("[Failed] dataset_append_row(): the test row could not be created.\n");
    return EXIT_FAILURE;
  }
  if (dataset_append_row(NULL, row) != -1) {
    printf("[Failed] dataset_append_row(NULL, x) failed: expected -1.\n");
    exit_status = EXIT_FAILURE;
  } else {
    printf("[Passed] dataset_append_row(NULL, x) is -1.\n");
  }
  // A dataset with a NULL row.
  struct dataset *data = dataset_create();
  if (data == NULL) {
    printf("[Failed] dataset_append_row(): the test dataset could not be created.\n");
    data_row_destroy(row);
    return EXIT_FAILURE;
  }
  if (dataset_append_row(data, NULL) != -1) {
    printf("[Failed] dataset_append_row(x, NULL) failed: expected -1.\n");
    exit_status = EXIT_FAILURE;
  } else {
    printf("[Passed] dataset_append_row(x, NULL) is -1.\n");
  }
  // Clean up: the dataset is still empty.
  dataset_destroy(data);
  data_row_destroy(row);
  // Return exit status.
  return exit_status;
}

/**
 * Check the dataset's state after the first row was appended.
 *
 * The size must be 1, and the iterator and the last row must point at the
 * new row.
 *
 * @param struct dataset *data
 *   The dataset the row was appended to.
 * @param struct data_row *first_row
 *   The row that was appended.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the checks pass, otherwise EXIT_FAILURE.
 */
static int check_dataset_after_first_append(struct dataset *data, struct data_row *first_row) {
  // The exit status of the checks below.
  int exit_status = EXIT_SUCCESS;
  if (data->size != 1) {
    printf("[Failed] The dataset size after the first append failed: expected 1, got %d.\n", data->size);
    exit_status = EXIT_FAILURE;
  } else {
    printf("[Passed] The dataset size after the first append is 1.\n");
  }
  if (data->iterator != first_row || data->last != first_row) {
    printf("[Failed] The first append failed: the iterator or the last row is wrong.\n");
    exit_status = EXIT_FAILURE;
  } else {
    printf("[Passed] The first append sets the iterator and the last row to the new row.\n");
  }
  // Return exit status.
  return exit_status;
}

/**
 * Check the dataset's state after the second row was appended.
 *
 * The size must be 2, the iterator must still point at the first row, the
 * rows must link in the order they were appended, and the last row must be
 * the second row.
 *
 * @param struct dataset *data
 *   The dataset both rows were appended to.
 * @param struct data_row *first_row
 *   The first row appended.
 * @param struct data_row *second_row
 *   The second row appended.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the checks pass, otherwise EXIT_FAILURE.
 */
static int check_dataset_after_second_append(struct dataset *data, struct data_row *first_row, struct data_row *second_row) {
  // The exit status of the checks below.
  int exit_status = EXIT_SUCCESS;
  if (data->size != 2) {
    printf("[Failed] The dataset size after the second append failed: expected 2, got %d.\n", data->size);
    exit_status = EXIT_FAILURE;
  } else {
    printf("[Passed] The dataset size after the second append is 2.\n");
  }
  if (data->iterator != first_row) {
    printf("[Failed] The second append failed: the iterator no longer points at the first row.\n");
    exit_status = EXIT_FAILURE;
  } else {
    printf("[Passed] The iterator still points at the first row.\n");
  }
  if (first_row->next != second_row || second_row->previous != first_row) {
    printf("[Failed] The second append failed: the rows are not linked.\n");
    exit_status = EXIT_FAILURE;
  } else {
    printf("[Passed] The rows link in the order they were appended.\n");
  }
  if (data->last != second_row) {
    printf("[Failed] The second append failed: the last row is wrong.\n");
    exit_status = EXIT_FAILURE;
  } else {
    printf("[Passed] The last row is the row appended last.\n");
  }
  // Return exit status.
  return exit_status;
}

/**
 * Test dataset_append_row().
 *
 * The function must reject a NULL dataset or row (see
 * check_append_row_rejects_null()). The first row becomes the first and the
 * last row; the second row links after the first; the size grows by one and
 * the iterator keeps pointing at the first row.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_dataset_append_row_unit_tests() {
  // Show friendly message.
  printf("------------------- dataset_append_row(x, x) -------------------\n");
  // The exit status of the NULL cases below.
  int exit_status = check_append_row_rejects_null();
  // Create the dataset to append to.
  struct dataset *data = dataset_create();
  if (data == NULL) {
    printf("[Failed] dataset_append_row(): the test dataset could not be created.\n");
    printf("\n");
    return EXIT_FAILURE;
  }
  // The first row becomes the first and the last row of the dataset.
  struct data_row *first_row = data_row_create();
  if (first_row == NULL) {
    printf("[Failed] dataset_append_row(): the first test row could not be created.\n");
    dataset_destroy(data);
    printf("\n");
    return EXIT_FAILURE;
  }
  if (dataset_append_row(data, first_row) != 0) {
    printf("[Failed] dataset_append_row(x, x) failed: expected 0.\n");
    data_row_destroy(first_row);
    dataset_destroy(data);
    printf("\n");
    return EXIT_FAILURE;
  }
  if (check_dataset_after_first_append(data, first_row) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // The second row links after the first.
  struct data_row *second_row = data_row_create();
  if (second_row == NULL) {
    printf("[Failed] dataset_append_row(): the second test row could not be created.\n");
    dataset_destroy(data);
    printf("\n");
    return EXIT_FAILURE;
  }
  if (dataset_append_row(data, second_row) != 0) {
    printf("[Failed] dataset_append_row(x, x) failed: expected 0.\n");
    data_row_destroy(second_row);
    dataset_destroy(data);
    printf("\n");
    return EXIT_FAILURE;
  }
  if (check_dataset_after_second_append(data, first_row, second_row) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Destroy the dataset; it frees the rows.
  dataset_destroy(data);
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Test data_entry_print_int().
 *
 * Each case prints an entry and checks the exact text: the value's decimal
 * text. A NULL entry and an entry with no value must write the function's
 * message and return.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_data_entry_print_int_unit_tests() {
  // Show friendly message.
  printf("------------------- data_entry_print_int(x) -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // The values to print and the text expected from each, row by row.
  const int case_values[] = {42, -7, 0};
  const char *case_texts[] = {"42", "-7", "0"};
  // Calculate the number of cases to test.
  int num_cases = sizeof(case_values) / sizeof(case_values[0]);
  for (int i = 0; i < num_cases; i++) {
    // Create the entry over the value.
    struct data_entry *entry = data_entry_create_int(case_values[i]);
    if (entry == NULL) {
      printf("[Failed] data_entry_print_int(%d): the entry could not be created.\n", case_values[i]);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // Name the case for the messages.
    char case_name[64];
    snprintf(case_name, sizeof(case_name), "data_entry_print_int(%d)", case_values[i]);
    // Capture what the print function writes and check the text.
    char *printed_text = NULL;
    if (capture_entry_print(&data_entry_print_int, entry, &printed_text) == EXIT_FAILURE) {
      printf("[Failed] %s: the printed text could not be captured.\n", case_name);
      exit_status = EXIT_FAILURE;
    } else if (check_printed_text(case_name, printed_text, case_texts[i]) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
    // Destroy the entry.
    data_entry_destroy(entry);
  }
  // A NULL entry: the function must write its message and return.
  char *printed_text = NULL;
  if (capture_entry_print(&data_entry_print_int, NULL, &printed_text) == EXIT_FAILURE) {
    printf("[Failed] data_entry_print_int(NULL): the printed text could not be captured.\n");
    exit_status = EXIT_FAILURE;
  } else if (check_printed_text("data_entry_print_int(NULL)", printed_text, INVALID_ENTRY_MESSAGE) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // An entry with no value: the same message.
  struct data_entry *empty_entry = data_entry_create(NULL);
  if (empty_entry == NULL) {
    printf("[Failed] data_entry_print_int(): the empty entry could not be created.\n");
    exit_status = EXIT_FAILURE;
  } else {
    printed_text = NULL;
    if (capture_entry_print(&data_entry_print_int, empty_entry, &printed_text) == EXIT_FAILURE) {
      printf("[Failed] data_entry_print_int(empty): the printed text could not be captured.\n");
      exit_status = EXIT_FAILURE;
    } else if (check_printed_text("data_entry_print_int(empty)", printed_text, INVALID_ENTRY_MESSAGE) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
    // Destroy the entry; it holds no value to free.
    data_entry_destroy(empty_entry);
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Test data_entry_print_string().
 *
 * Each case prints an entry and checks the exact text: the string between
 * single quotes. A NULL entry and an entry with no value must write the
 * function's message and return.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_data_entry_print_string_unit_tests() {
  // Show friendly message.
  printf("------------------- data_entry_print_string(x) -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // The strings to print and the text expected from each, row by row: a word,
  // a longer text and the empty string.
  const char *case_values[] = {"abc", "12 + 34", ""};
  const char *case_texts[] = {"'abc'", "'12 + 34'", "''"};
  // Calculate the number of cases to test.
  int num_cases = sizeof(case_values) / sizeof(case_values[0]);
  for (int i = 0; i < num_cases; i++) {
    // Copy the string to the heap: the entry takes it over and frees it on
    // destroy.
    char *string_copy = st_copy_string(case_values[i]);
    if (string_copy == NULL) {
      printf("[Failed] data_entry_print_string(\"%s\"): the test string could not be copied.\n", case_values[i]);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // Create the entry over the string.
    struct data_entry *entry = data_entry_create(string_copy);
    if (entry == NULL) {
      printf("[Failed] data_entry_print_string(\"%s\"): the entry could not be created.\n", case_values[i]);
      free(string_copy);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // Name the case for the messages.
    char case_name[64];
    snprintf(case_name, sizeof(case_name), "data_entry_print_string(\"%s\")", case_values[i]);
    // Capture what the print function writes and check the text.
    if (check_entry_print(&data_entry_print_string, entry, case_name, case_texts[i]) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
    // Destroy the entry; it frees the string.
    data_entry_destroy(entry);
  }
  // A NULL entry: the function must write its message and return.
  if (check_entry_print(&data_entry_print_string, NULL, "data_entry_print_string(NULL)", INVALID_ENTRY_MESSAGE) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // An entry with no value: the same message.
  struct data_entry *empty_entry = data_entry_create(NULL);
  if (empty_entry == NULL) {
    printf("[Failed] data_entry_print_string(): the empty entry could not be created.\n");
    exit_status = EXIT_FAILURE;
  } else {
    if (check_entry_print(&data_entry_print_string, empty_entry, "data_entry_print_string(empty)", INVALID_ENTRY_MESSAGE) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
    // Destroy the entry; it holds no value to free.
    data_entry_destroy(empty_entry);
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Capture the text vector_print() writes for the vector: the reference text
 * the data entry's print must match.
 *
 * @param struct vector *vector_value
 *   The vector to print.
 * @param char **vector_text
 *   On success, points to the captured text in a heap block; the caller frees
 *   it with free(). The helper sets it to NULL on failure.
 *
 * @return int
 *   Returns EXIT_SUCCESS on success, otherwise EXIT_FAILURE.
 */
static int capture_vector_reference_text(struct vector *vector_value, char **vector_text) {
  *vector_text = NULL;
  // Capture the output vector_print() writes.
  if (begin_stdout_capture() == EXIT_FAILURE) {
    printf("[Failed] data_entry_print_vector(): standard output could not be captured.\n");
    return EXIT_FAILURE;
  }
  // Print the vector: the reference text.
  vector_print(vector_value);
  // Restore the output and read the captured text.
  if (end_stdout_capture(vector_text) == EXIT_FAILURE) {
    printf("[Failed] data_entry_print_vector(): the reference text could not be read.\n");
    return EXIT_FAILURE;
  }
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Check that the data entry's text matches the vector's text, and that the
 * text is not empty.
 *
 * @param char *entry_text
 *   The text data_entry_print_vector() wrote; this function does not free it.
 * @param char *vector_text
 *   The text vector_print() wrote; this function does not free it.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the texts match, otherwise EXIT_FAILURE.
 */
static int check_entry_print_matches_vector(char *entry_text, char *vector_text) {
  // The entry must print exactly what the vector prints, and the vector always
  // prints at least its brackets.
  if (entry_text == NULL || vector_text == NULL) {
    if (entry_text == NULL) {
      printf("[Failed] data_entry_print_vector(): the captured text could not be read.\n");
    }
    return EXIT_FAILURE;
  } else if (strcmp(entry_text, vector_text) != 0) {
    printf("[Failed] data_entry_print_vector() failed: expected '%s', got '%s'.\n", vector_text, entry_text);
    return EXIT_FAILURE;
  } else if (entry_text[0] == '\0') {
    printf("[Failed] data_entry_print_vector() failed: the captured text is empty.\n");
    return EXIT_FAILURE;
  }
  printf("[Passed] data_entry_print_vector() prints what the vector prints: %s.\n", vector_text);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Check the data entry print's cases with no value to print: a NULL entry and
 * an entry with no value.
 *
 * Both must write the function's message and return.
 *
 * @return int
 *   Returns EXIT_SUCCESS if both cases pass, otherwise EXIT_FAILURE.
 */
static int check_entry_print_vector_invalid_entries() {
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // A NULL entry: the function must write its message and return.
  if (check_entry_print(&data_entry_print_vector, NULL, "data_entry_print_vector(NULL)", INVALID_ENTRY_MESSAGE) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // An entry with no value: the same message.
  struct data_entry *empty_entry = data_entry_create(NULL);
  if (empty_entry == NULL) {
    printf("[Failed] data_entry_print_vector(): the empty entry could not be created.\n");
    exit_status = EXIT_FAILURE;
  } else {
    if (check_entry_print(&data_entry_print_vector, empty_entry, "data_entry_print_vector(empty)", INVALID_ENTRY_MESSAGE) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
    // Destroy the entry; it holds no value to free.
    data_entry_destroy(empty_entry);
  }
  // Return exit status.
  return exit_status;
}

/**
 * Test data_entry_print_vector().
 *
 * The case prints an entry that holds a vector and checks the exact text: it
 * must be the text vector_print() writes for the same vector. A NULL entry and
 * an entry with no value must write the function's message and return.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_data_entry_print_vector_unit_tests() {
  // Show friendly message.
  printf("------------------- data_entry_print_vector(x) -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // Create the vector the entry will hold.
  struct vector *vector_value = vector_create(3);
  if (vector_value == NULL) {
    printf("[Failed] data_entry_print_vector(): the test vector could not be created.\n");
    printf("\n");
    return EXIT_FAILURE;
  }
  // Set the vector's values, one per line.
  double *first_set_value = vector_set(vector_value, 0, 1.0);
  double *second_set_value = vector_set(vector_value, 1, 2.0);
  double *third_set_value = vector_set(vector_value, 2, 3.0);
  if (first_set_value == NULL || second_set_value == NULL || third_set_value == NULL) {
    printf("[Failed] data_entry_print_vector(): the test vector could not be filled.\n");
    vector_destroy(vector_value);
    printf("\n");
    return EXIT_FAILURE;
  }
  // Create the entry over the vector: the entry takes it over.
  struct data_entry *entry = data_entry_create(vector_value);
  if (entry == NULL) {
    printf("[Failed] data_entry_print_vector(): the entry could not be created.\n");
    vector_destroy(vector_value);
    printf("\n");
    return EXIT_FAILURE;
  }
  // Capture what the data entry prints.
  char *entry_text = NULL;
  if (capture_entry_print(&data_entry_print_vector, entry, &entry_text) == EXIT_FAILURE) {
    printf("[Failed] data_entry_print_vector(): the printed text could not be captured.\n");
    exit_status = EXIT_FAILURE;
  }
  // Capture what the vector itself prints: the reference text.
  char *vector_text = NULL;
  if (capture_vector_reference_text(vector_value, &vector_text) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // The entry must print exactly what the vector prints.
  if (check_entry_print_matches_vector(entry_text, vector_text) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Free the captured texts.
  free(entry_text);
  free(vector_text);
  // Clean up: the vector needs its own destroy function, which frees its
  // items; the data entry would free its block with free() only. Destroy the
  // vector first, then clear the entry's pointer so the entry destroy does not
  // free the vector block a second time.
  vector_destroy(vector_value);
  entry->data = NULL;
  data_entry_destroy(entry);
  // The cases with no value to print.
  if (check_entry_print_vector_invalid_entries() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Check that data_entries_print() prints three entries in order and separated.
 *
 * The collection holds the entries 1, 2 and 3; the print must be "1, 2, 3".
 *
 * @return int
 *   Returns EXIT_SUCCESS if the case passes, otherwise EXIT_FAILURE.
 */
static int check_entries_print_three_entries() {
  // The exit status of the case below.
  int exit_status = EXIT_SUCCESS;
  // The first case: three entries, printed in order and separated.
  const int three_values[] = {1, 2, 3};
  struct data_entries *entries = data_entries_create(3);
  if (entries == NULL) {
    printf("[Failed] data_entries_print(): the test collection could not be created.\n");
    return EXIT_FAILURE;
  }
  int entries_ok = 1;
  for (int i = 0; i < 3; i++) {
    entries->entries[i] = data_entry_create_int(three_values[i]);
    if (entries->entries[i] == NULL) {
      entries_ok = 0;
    }
  }
  if (entries_ok == 0) {
    printf("[Failed] data_entries_print(): the test entries could not be created.\n");
    data_entries_destroy(entries);
    return EXIT_FAILURE;
  }
  char *printed_text = NULL;
  if (capture_entries_print(entries, &data_entry_print_int, &printed_text) == EXIT_FAILURE) {
    printf("[Failed] data_entries_print(x, x): the printed text could not be captured.\n");
    exit_status = EXIT_FAILURE;
  } else if (check_printed_text("data_entries_print(x, x)", printed_text, "1, 2, 3") == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Destroy the collection.
  data_entries_destroy(entries);
  // Return exit status.
  return exit_status;
}

/**
 * Check that data_entries_print() prints one entry with no separator.
 *
 * The collection holds the entry 7; the print must be "7".
 *
 * @return int
 *   Returns EXIT_SUCCESS if the case passes, otherwise EXIT_FAILURE.
 */
static int check_entries_print_one_entry() {
  // The exit status of the case below.
  int exit_status = EXIT_SUCCESS;
  // The second case: one entry, with no separator.
  struct data_entries *entries = data_entries_create(1);
  if (entries == NULL) {
    printf("[Failed] data_entries_print(): the test collection could not be created.\n");
    return EXIT_FAILURE;
  }
  entries->entries[0] = data_entry_create_int(7);
  if (entries->entries[0] == NULL) {
    printf("[Failed] data_entries_print(): the test entry could not be created.\n");
    data_entries_destroy(entries);
    return EXIT_FAILURE;
  }
  char *printed_text = NULL;
  if (capture_entries_print(entries, &data_entry_print_int, &printed_text) == EXIT_FAILURE) {
    printf("[Failed] data_entries_print(one): the printed text could not be captured.\n");
    exit_status = EXIT_FAILURE;
  } else if (check_printed_text("data_entries_print(one)", printed_text, "7") == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Destroy the collection.
  data_entries_destroy(entries);
  // Return exit status.
  return exit_status;
}

/**
 * Check that data_entries_print() skips a NULL slot in a collection.
 *
 * The collection holds the entries 1 and 3 with a NULL slot in the middle;
 * the print must be "1, 3".
 *
 * @return int
 *   Returns EXIT_SUCCESS if the case passes, otherwise EXIT_FAILURE.
 */
static int check_entries_print_null_slot() {
  // The exit status of the case below.
  int exit_status = EXIT_SUCCESS;
  // The third case: a NULL slot in the middle; the function skips it.
  struct data_entries *entries = data_entries_create(3);
  if (entries == NULL) {
    printf("[Failed] data_entries_print(): the test collection could not be created.\n");
    return EXIT_FAILURE;
  }
  entries->entries[0] = data_entry_create_int(1);
  entries->entries[2] = data_entry_create_int(3);
  if (entries->entries[0] == NULL || entries->entries[2] == NULL) {
    printf("[Failed] data_entries_print(): the test entries could not be created.\n");
    data_entries_destroy(entries);
    return EXIT_FAILURE;
  }
  char *printed_text = NULL;
  if (capture_entries_print(entries, &data_entry_print_int, &printed_text) == EXIT_FAILURE) {
    printf("[Failed] data_entries_print(hole): the printed text could not be captured.\n");
    exit_status = EXIT_FAILURE;
  } else if (check_printed_text("data_entries_print(hole)", printed_text, "1, 3") == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Destroy the collection; it frees the entries and skips the NULL slot.
  data_entries_destroy(entries);
  // Return exit status.
  return exit_status;
}

/**
 * Check that data_entries_print() writes nothing for a NULL collection.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the case passes, otherwise EXIT_FAILURE.
 */
static int check_entries_print_null_collection() {
  // A NULL collection: the function must write nothing and return.
  char *printed_text = NULL;
  if (capture_entries_print(NULL, &data_entry_print_int, &printed_text) == EXIT_FAILURE) {
    printf("[Failed] data_entries_print(NULL, x): the printed text could not be captured.\n");
    return EXIT_FAILURE;
  }
  if (check_printed_text("data_entries_print(NULL, x)", printed_text, "") == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Check that data_entries_print() writes nothing for a NULL print function.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the case passes, otherwise EXIT_FAILURE.
 */
static int check_entries_print_null_print_function() {
  // The exit status of the case below.
  int exit_status = EXIT_SUCCESS;
  // A NULL print function: the function must write nothing and return.
  struct data_entries *entries = data_entries_create(1);
  if (entries == NULL) {
    printf("[Failed] data_entries_print(): the test collection could not be created.\n");
    return EXIT_FAILURE;
  }
  entries->entries[0] = data_entry_create_int(1);
  if (entries->entries[0] == NULL) {
    printf("[Failed] data_entries_print(): the test entry could not be created.\n");
    data_entries_destroy(entries);
    return EXIT_FAILURE;
  }
  char *printed_text = NULL;
  if (capture_entries_print(entries, NULL, &printed_text) == EXIT_FAILURE) {
    printf("[Failed] data_entries_print(x, NULL): the printed text could not be captured.\n");
    exit_status = EXIT_FAILURE;
  } else if (check_printed_text("data_entries_print(x, NULL)", printed_text, "") == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Destroy the collection.
  data_entries_destroy(entries);
  // Return exit status.
  return exit_status;
}

/**
 * Test data_entries_print().
 *
 * Each case prints a collection and checks the exact text: the entries in
 * order, separated by a comma and a space, with no trailing separator. The
 * cases cover three entries, one entry, a NULL slot, a NULL collection and a
 * NULL print function.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_data_entries_print_unit_tests() {
  // Show friendly message.
  printf("------------------- data_entries_print(x, x) -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  if (check_entries_print_three_entries() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_entries_print_one_entry() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_entries_print_null_slot() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_entries_print_null_collection() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_entries_print_null_print_function() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Check that dataset_print() prints a dataset with two rows.
 *
 * The dataset holds two rows, each with two inputs and one output; the print
 * must hold the separator lines, the row count and one line per row in the
 * documented format.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the case passes, otherwise EXIT_FAILURE.
 */
static int check_dataset_print_two_rows() {
  // The exit status of the case below.
  int exit_status = EXIT_SUCCESS;
  const int first_inputs[] = {1, 2};
  const int second_inputs[] = {4, 5};
  // Create the dataset.
  struct dataset *data = dataset_create();
  if (data == NULL) {
    printf("[Failed] dataset_print(): the test dataset could not be created.\n");
    return EXIT_FAILURE;
  }
  // The first test row.
  struct data_row *first_row = create_test_row(first_inputs, 2, 3);
  if (first_row == NULL || dataset_append_row(data, first_row) != 0) {
    printf("[Failed] dataset_print(): the first test row could not be created.\n");
    if (first_row != NULL) {
      data_row_destroy(first_row);
    }
    dataset_destroy(data);
    return EXIT_FAILURE;
  }
  // The second test row.
  struct data_row *second_row = create_test_row(second_inputs, 2, 9);
  if (second_row == NULL || dataset_append_row(data, second_row) != 0) {
    printf("[Failed] dataset_print(): the second test row could not be created.\n");
    if (second_row != NULL) {
      data_row_destroy(second_row);
    }
    dataset_destroy(data);
    return EXIT_FAILURE;
  }
  // Capture what dataset_print() writes and check the text.
  char *printed_text = NULL;
  if (capture_dataset_print(data, &data_entry_print_int, &printed_text) == EXIT_FAILURE) {
    printf("[Failed] dataset_print(): the printed text could not be captured.\n");
    exit_status = EXIT_FAILURE;
  } else {
    // The text the two-row dataset must print, in the documented format.
    char expected_text[256];
    snprintf(expected_text, sizeof(expected_text), "%s\nDataset: # rows 2.\nRow #1: Input [1, 2] - Output [3]\nRow #2: Input [4, 5] - Output [9]\n%s\n", PRINT_SEPARATOR, PRINT_SEPARATOR);
    if (check_printed_text("dataset_print()", printed_text, expected_text) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  // Destroy the dataset; it frees the rows.
  dataset_destroy(data);
  // Return exit status.
  return exit_status;
}

/**
 * Check that dataset_print() prints an empty dataset.
 *
 * The dataset holds no rows; the print must hold the separator lines and the
 * row count 0.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the case passes, otherwise EXIT_FAILURE.
 */
static int check_dataset_print_empty() {
  // The exit status of the case below.
  int exit_status = EXIT_SUCCESS;
  // Create the dataset.
  struct dataset *data = dataset_create();
  if (data == NULL) {
    printf("[Failed] dataset_print(): the empty test dataset could not be created.\n");
    return EXIT_FAILURE;
  }
  // Capture what dataset_print() writes and check the text.
  char *printed_text = NULL;
  if (capture_dataset_print(data, &data_entry_print_int, &printed_text) == EXIT_FAILURE) {
    printf("[Failed] dataset_print(empty): the printed text could not be captured.\n");
    exit_status = EXIT_FAILURE;
  } else {
    // The text the empty dataset must print.
    char expected_text[128];
    snprintf(expected_text, sizeof(expected_text), "%s\nDataset: # rows 0.\n%s\n", PRINT_SEPARATOR, PRINT_SEPARATOR);
    if (check_printed_text("dataset_print(empty)", printed_text, expected_text) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  // Destroy the dataset.
  dataset_destroy(data);
  // Return exit status.
  return exit_status;
}

/**
 * Check that dataset_print() writes its message for a NULL dataset.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the case passes, otherwise EXIT_FAILURE.
 */
static int check_dataset_print_null() {
  // A NULL dataset: the function must write its message and return.
  char *printed_text = NULL;
  if (capture_dataset_print(NULL, &data_entry_print_int, &printed_text) == EXIT_FAILURE) {
    printf("[Failed] dataset_print(NULL, x): the printed text could not be captured.\n");
    return EXIT_FAILURE;
  }
  if (check_printed_text("dataset_print(NULL, x)", printed_text, NULL_DATASET_MESSAGE) == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Test dataset_print().
 *
 * Each case prints a dataset and checks the exact text: the separator lines,
 * the row count, and one line per row in the documented format. The cases
 * cover a dataset with two rows, an empty dataset and a NULL dataset.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_dataset_print_unit_tests() {
  // Show friendly message.
  printf("------------------- dataset_print(x, x) -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  if (check_dataset_print_two_rows() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_dataset_print_empty() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_dataset_print_null() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Check the row of the dataset dataset_encode() produced.
 *
 * The test encoder adds one to every value: the inputs must hold 3 and 4, one
 * more than the raw 2 and 3, and the output must hold 6, one more than the raw
 * 5.
 *
 * @param struct data_row *encoded_row
 *   The encoded row to check.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the checks pass, otherwise EXIT_FAILURE.
 */
static int check_encoded_dataset_row(struct data_row *encoded_row) {
  // The exit status of the checks below.
  int exit_status = EXIT_SUCCESS;
  // The inputs must hold the encoded values: one more than the raw ones.
  if (encoded_row->inputs == NULL || encoded_row->inputs->size != 2) {
    printf("[Failed] The encoded inputs failed: expected two entries.\n");
    exit_status = EXIT_FAILURE;
  } else {
    int first_input = *(int *)encoded_row->inputs->entries[0]->data;
    int second_input = *(int *)encoded_row->inputs->entries[1]->data;
    if (first_input != 3 || second_input != 4) {
      printf("[Failed] The encoded inputs failed: expected 3 and 4, got %d and %d.\n", first_input, second_input);
      exit_status = EXIT_FAILURE;
    } else {
      printf("[Passed] The encoded inputs are 3 and 4, one more than the raw ones.\n");
    }
  }
  // The output must hold the encoded value: one more than the raw one.
  if (encoded_row->outputs == NULL || encoded_row->outputs->size != 1) {
    printf("[Failed] The encoded output failed: expected one entry.\n");
    exit_status = EXIT_FAILURE;
  } else {
    int output_value = *(int *)encoded_row->outputs->entries[0]->data;
    if (output_value != 6) {
      printf("[Failed] The encoded output failed: expected 6, got %d.\n", output_value);
      exit_status = EXIT_FAILURE;
    } else {
      printf("[Passed] The encoded output is 6, one more than the raw one.\n");
    }
  }
  // Return exit status.
  return exit_status;
}

/**
 * Test dataset_encode().
 *
 * A NULL dataset must return NULL. The other case encodes a one-row dataset
 * with the test encoder, which adds one to every value: the encoded dataset
 * must hold the one row with the encoded inputs and output.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_dataset_encode_unit_tests() {
  // Show friendly message.
  printf("------------------- dataset_encode(x, x, x, x) -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // A NULL dataset: the encode must return NULL.
  if (dataset_encode(NULL, NULL, 0, &encode_entry_add_one) != NULL) {
    printf("[Failed] dataset_encode(NULL, x, x, x) failed: expected NULL.\n");
    exit_status = EXIT_FAILURE;
  } else {
    printf("[Passed] dataset_encode(NULL, x, x, x) is NULL.\n");
  }
  // The raw dataset: one row with two inputs and one output.
  const int raw_inputs[] = {2, 3};
  struct dataset *raw_dataset = create_test_dataset(raw_inputs, 2, 5);
  if (raw_dataset == NULL) {
    printf("[Failed] dataset_encode(): the test dataset could not be created.\n");
    printf("\n");
    return EXIT_FAILURE;
  }
  // Encode the dataset with the test encoder.
  struct dataset *encoded_dataset = dataset_encode(raw_dataset, NULL, 0, &encode_entry_add_one);
  if (encoded_dataset == NULL) {
    printf("[Failed] dataset_encode(x, x, x, x) failed: expected the encoded dataset.\n");
    dataset_destroy(raw_dataset);
    printf("\n");
    return EXIT_FAILURE;
  }
  printf("[Passed] dataset_encode(x, x, x, x) encodes the dataset.\n");
  // The encoded dataset must hold the one encoded row.
  struct data_row *encoded_row = NULL;
  if (encoded_dataset->size == 1 && encoded_dataset->iterator != NULL) {
    encoded_row = encoded_dataset->iterator;
    printf("[Passed] The encoded dataset holds the one row.\n");
  } else {
    printf("[Failed] The encoded dataset failed: expected 1 row, got %d.\n", encoded_dataset->size);
    exit_status = EXIT_FAILURE;
  }
  if (encoded_row != NULL) {
    if (check_encoded_dataset_row(encoded_row) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  // Destroy the datasets.
  dataset_destroy(encoded_dataset);
  dataset_destroy(raw_dataset);
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Check the row of the dataset dataset_int_encode() produced.
 *
 * Each string becomes one entry per character, holding the character's index
 * in the tokens: the inputs must hold 0, 1, 2 and 9, and the output must hold
 * 5.
 *
 * @param struct data_row *encoded_row
 *   The encoded row to check.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the checks pass, otherwise EXIT_FAILURE.
 */
static int check_int_encoded_dataset_row(struct data_row *encoded_row) {
  // The exit status of the checks below.
  int exit_status = EXIT_SUCCESS;
  // The inputs must hold the indices of the characters: 0, 1 and 2 from
  // "012", then 9 from "9".
  if (encoded_row->inputs == NULL || encoded_row->inputs->size != 4) {
    printf("[Failed] The encoded inputs failed: expected four entries.\n");
    exit_status = EXIT_FAILURE;
  } else {
    const int expected_inputs[] = {0, 1, 2, 9};
    int inputs_ok = 1;
    for (int i = 0; i < 4; i++) {
      int encoded_value = *(int *)encoded_row->inputs->entries[i]->data;
      if (encoded_value != expected_inputs[i]) {
        inputs_ok = 0;
      }
    }
    if (inputs_ok == 0) {
      printf("[Failed] The encoded inputs failed: expected 0, 1, 2 and 9.\n");
      exit_status = EXIT_FAILURE;
    } else {
      printf("[Passed] The encoded inputs are 0, 1, 2 and 9, the characters' indices.\n");
    }
  }
  // The output must hold the index of "5": 5.
  if (encoded_row->outputs == NULL || encoded_row->outputs->size != 1) {
    printf("[Failed] The encoded output failed: expected one entry.\n");
    exit_status = EXIT_FAILURE;
  } else {
    int encoded_value = *(int *)encoded_row->outputs->entries[0]->data;
    if (encoded_value != 5) {
      printf("[Failed] The encoded output failed: expected 5, got %d.\n", encoded_value);
      exit_status = EXIT_FAILURE;
    } else {
      printf("[Passed] The encoded output is 5, the character's index.\n");
    }
  }
  // Return exit status.
  return exit_status;
}

/**
 * Test dataset_int_encode().
 *
 * A NULL dataset must return NULL. The other case encodes a one-row dataset of
 * strings with the digits' token set: each string becomes one entry per
 * character, holding the character's index in the tokens.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_dataset_int_encode_unit_tests() {
  // Show friendly message.
  printf("------------------- dataset_int_encode(x, x, x) -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // A NULL dataset: the encode must return NULL.
  if (dataset_int_encode(NULL, NULL, 0) != NULL) {
    printf("[Failed] dataset_int_encode(NULL, x, x) failed: expected NULL.\n");
    exit_status = EXIT_FAILURE;
  } else {
    printf("[Passed] dataset_int_encode(NULL, x, x) is NULL.\n");
  }
  // The token set the strings encode with.
  char tokens[] = "0123456789";
  int tokens_size = (int)strlen(tokens);
  // The string dataset: "012" and "9" as inputs, "5" as output.
  const char *string_inputs[] = {"012", "9"};
  struct dataset *string_dataset = create_test_string_dataset(string_inputs, 2, "5");
  if (string_dataset == NULL) {
    printf("[Failed] dataset_int_encode(): the test dataset could not be created.\n");
    printf("\n");
    return EXIT_FAILURE;
  }
  // Encode the strings with the token set.
  struct dataset *int_dataset = dataset_int_encode(string_dataset, tokens, tokens_size);
  if (int_dataset == NULL) {
    printf("[Failed] dataset_int_encode(x, x, x) failed: expected the encoded dataset.\n");
    dataset_destroy(string_dataset);
    printf("\n");
    return EXIT_FAILURE;
  }
  printf("[Passed] dataset_int_encode(x, x, x) encodes the dataset.\n");
  // The encoded dataset must hold the one encoded row.
  struct data_row *encoded_row = NULL;
  if (int_dataset->size == 1 && int_dataset->iterator != NULL) {
    encoded_row = int_dataset->iterator;
    printf("[Passed] The encoded dataset holds the one row.\n");
  } else {
    printf("[Failed] The encoded dataset failed: expected 1 row, got %d.\n", int_dataset->size);
    exit_status = EXIT_FAILURE;
  }
  if (encoded_row != NULL) {
    if (check_int_encoded_dataset_row(encoded_row) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  // Destroy the datasets.
  dataset_destroy(int_dataset);
  dataset_destroy(string_dataset);
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Check the row of the dataset dataset_string_encode() produced.
 *
 * Each integer becomes one entry holding its decimal text: the inputs must
 * hold "42" and "7", and the output must hold "49".
 *
 * @param struct data_row *encoded_row
 *   The encoded row to check.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the checks pass, otherwise EXIT_FAILURE.
 */
static int check_string_encoded_dataset_row(struct data_row *encoded_row) {
  // The exit status of the checks below.
  int exit_status = EXIT_SUCCESS;
  // The inputs must hold the decimal texts of the values.
  if (encoded_row->inputs == NULL || encoded_row->inputs->size != 2) {
    printf("[Failed] The encoded inputs failed: expected two entries.\n");
    exit_status = EXIT_FAILURE;
  } else {
    const char *expected_inputs[] = {"42", "7"};
    int inputs_ok = 1;
    for (int i = 0; i < 2; i++) {
      char *encoded_text = (char *)encoded_row->inputs->entries[i]->data;
      if (encoded_text == NULL || strcmp(encoded_text, expected_inputs[i]) != 0) {
        inputs_ok = 0;
      }
    }
    if (inputs_ok == 0) {
      printf("[Failed] The encoded inputs failed: expected '42' and '7'.\n");
      exit_status = EXIT_FAILURE;
    } else {
      printf("[Passed] The encoded inputs are '42' and '7', the values' decimal texts.\n");
    }
  }
  // The output must hold the decimal text of the value: "49".
  if (encoded_row->outputs == NULL || encoded_row->outputs->size != 1) {
    printf("[Failed] The encoded output failed: expected one entry.\n");
    exit_status = EXIT_FAILURE;
  } else {
    char *encoded_text = (char *)encoded_row->outputs->entries[0]->data;
    if (encoded_text == NULL || strcmp(encoded_text, "49") != 0) {
      printf("[Failed] The encoded output failed: expected '49'.\n");
      exit_status = EXIT_FAILURE;
    } else {
      printf("[Passed] The encoded output is '49', the value's decimal text.\n");
    }
  }
  // Return exit status.
  return exit_status;
}

/**
 * Test dataset_string_encode().
 *
 * A NULL dataset must return NULL. The other case encodes a one-row dataset of
 * integers: each integer becomes one entry holding its decimal text.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_dataset_string_encode_unit_tests() {
  // Show friendly message.
  printf("------------------- dataset_string_encode(x) -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // A NULL dataset: the encode must return NULL.
  if (dataset_string_encode(NULL) != NULL) {
    printf("[Failed] dataset_string_encode(NULL) failed: expected NULL.\n");
    exit_status = EXIT_FAILURE;
  } else {
    printf("[Passed] dataset_string_encode(NULL) is NULL.\n");
  }
  // The integer dataset: 42 and 7 as inputs, 49 as output.
  const int raw_inputs[] = {42, 7};
  struct dataset *int_dataset = create_test_dataset(raw_inputs, 2, 49);
  if (int_dataset == NULL) {
    printf("[Failed] dataset_string_encode(): the test dataset could not be created.\n");
    printf("\n");
    return EXIT_FAILURE;
  }
  // Encode the integers.
  struct dataset *string_dataset = dataset_string_encode(int_dataset);
  if (string_dataset == NULL) {
    printf("[Failed] dataset_string_encode(x) failed: expected the encoded dataset.\n");
    dataset_destroy(int_dataset);
    printf("\n");
    return EXIT_FAILURE;
  }
  printf("[Passed] dataset_string_encode(x) encodes the dataset.\n");
  // The encoded dataset must hold the one encoded row.
  struct data_row *encoded_row = NULL;
  if (string_dataset->size == 1 && string_dataset->iterator != NULL) {
    encoded_row = string_dataset->iterator;
    printf("[Passed] The encoded dataset holds the one row.\n");
  } else {
    printf("[Failed] The encoded dataset failed: expected 1 row, got %d.\n", string_dataset->size);
    exit_status = EXIT_FAILURE;
  }
  if (encoded_row != NULL) {
    if (check_string_encoded_dataset_row(encoded_row) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  // Destroy the datasets.
  dataset_destroy(string_dataset);
  dataset_destroy(int_dataset);
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Check that a one-hot dataset destroys with no manual cleanup.
 *
 * The one-hot encoder stores a vector in each entry, and a vector owns the
 * items array vector_create() allocated inside it. Destroying the dataset
 * must free every vector and its items through the entries' own destroy
 * path, so this check destroys the encoded dataset with dataset_destroy()
 * alone and leaks nothing. Valgrind's Memcheck and LeakSanitizer watch this
 * path in the leak checks.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int check_one_hot_destroy_without_manual_cleanup(void) {
  // The integer dataset: 0 and 2 as inputs, 1 as output.
  const int raw_inputs[] = {0, 2};
  struct dataset *int_dataset = create_test_dataset(raw_inputs, 2, 1);
  if (int_dataset == NULL) {
    printf("[Failed] the one-hot destroy check: the test dataset could not be created.\n");
    return EXIT_FAILURE;
  }
  // One-hot encode the indices over three tokens.
  struct dataset *one_hot_dataset = dataset_one_hot_encode(int_dataset, 3);
  if (one_hot_dataset == NULL) {
    printf("[Failed] the one-hot destroy check: the encoded dataset could not be created.\n");
    dataset_destroy(int_dataset);
    return EXIT_FAILURE;
  }
  // Destroy the encoded dataset with no manual cleanup at all: the entries'
  // destroy path must free every vector and its items.
  dataset_destroy(one_hot_dataset);
  // Destroy the raw dataset.
  dataset_destroy(int_dataset);
  printf("[Passed] The one-hot dataset destroys with no manual cleanup.\n");
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Check the input vectors of the row dataset_one_hot_encode() produced.
 *
 * The inputs hold the one-hot vectors of the indices 1 and 2 over three
 * tokens: [0, 1, 0] and [0, 0, 1].
 *
 * @param struct data_row *encoded_row
 *   The encoded row to check.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the checks pass, otherwise EXIT_FAILURE.
 */
static int check_one_hot_encoded_inputs(struct data_row *encoded_row) {
  // The exit status of the case below.
  int exit_status = EXIT_SUCCESS;
  // The inputs must hold the one-hot vectors of the indices: [0, 1, 0] and
  // [0, 0, 1].
  const int expected_first_vector[] = {0, 1, 0};
  const int expected_second_vector[] = {0, 0, 1};
  if (encoded_row->inputs == NULL || encoded_row->inputs->size != 2) {
    printf("[Failed] The encoded inputs failed: expected two entries.\n");
    exit_status = EXIT_FAILURE;
  } else {
    struct vector *first_vector = (struct vector *)encoded_row->inputs->entries[0]->data;
    struct vector *second_vector = (struct vector *)encoded_row->inputs->entries[1]->data;
    int vectors_ok = 1;
    if (first_vector == NULL || second_vector == NULL) {
      vectors_ok = 0;
    } else if (first_vector->capacity != 3 || second_vector->capacity != 3) {
      vectors_ok = 0;
    } else {
      for (int i = 0; i < 3; i++) {
        double *first_value = vector_get(first_vector, i);
        double *second_value = vector_get(second_vector, i);
        if (first_value == NULL || *first_value != expected_first_vector[i]) {
          vectors_ok = 0;
        }
        if (second_value == NULL || *second_value != expected_second_vector[i]) {
          vectors_ok = 0;
        }
      }
    }
    if (vectors_ok == 0) {
      printf("[Failed] The encoded inputs failed: expected the vectors [0, 1, 0] and [0, 0, 1].\n");
      exit_status = EXIT_FAILURE;
    } else {
      printf("[Passed] The encoded inputs are the vectors [0, 1, 0] and [0, 0, 1].\n");
    }
  }
  // Return exit status.
  return exit_status;
}

/**
 * Check the output vector of the row dataset_one_hot_encode() produced.
 *
 * The output holds the one-hot vector of the index 0 over three tokens:
 * [1, 0, 0].
 *
 * @param struct data_row *encoded_row
 *   The encoded row to check.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the checks pass, otherwise EXIT_FAILURE.
 */
static int check_one_hot_encoded_output(struct data_row *encoded_row) {
  // The exit status of the case below.
  int exit_status = EXIT_SUCCESS;
  // The output must hold the one-hot vector of the index 0: [1, 0, 0].
  const int expected_output_vector[] = {1, 0, 0};
  if (encoded_row->outputs == NULL || encoded_row->outputs->size != 1) {
    printf("[Failed] The encoded output failed: expected one entry.\n");
    exit_status = EXIT_FAILURE;
  } else {
    struct vector *output_vector = (struct vector *)encoded_row->outputs->entries[0]->data;
    int output_ok = 1;
    if (output_vector == NULL || output_vector->capacity != 3) {
      output_ok = 0;
    } else {
      for (int i = 0; i < 3; i++) {
        double *output_value = vector_get(output_vector, i);
        if (output_value == NULL || *output_value != expected_output_vector[i]) {
          output_ok = 0;
        }
      }
    }
    if (output_ok == 0) {
      printf("[Failed] The encoded output failed: expected the vector [1, 0, 0].\n");
      exit_status = EXIT_FAILURE;
    } else {
      printf("[Passed] The encoded output is the vector [1, 0, 0].\n");
    }
  }
  // Return exit status.
  return exit_status;
}

/**
 * Check that dataset_one_hot_encode() rejects a value outside the tokens.
 *
 * The dataset holds the index 3 over three tokens; the encode must return
 * NULL.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the check passes, otherwise EXIT_FAILURE.
 */
static int check_one_hot_out_of_range_value() {
  // The exit status of the case below.
  int exit_status = EXIT_SUCCESS;
  // A value outside the tokens: the encode must return NULL.
  const int out_of_range_inputs[] = {3};
  struct dataset *out_of_range_dataset = create_test_dataset(out_of_range_inputs, 1, 0);
  if (out_of_range_dataset == NULL) {
    printf("[Failed] dataset_one_hot_encode(): the test dataset could not be created.\n");
    return EXIT_FAILURE;
  }
  if (dataset_one_hot_encode(out_of_range_dataset, 3) != NULL) {
    printf("[Failed] dataset_one_hot_encode() failed: expected NULL for the value outside the tokens.\n");
    exit_status = EXIT_FAILURE;
  } else {
    printf("[Passed] dataset_one_hot_encode() is NULL for the value outside the tokens.\n");
  }
  // Destroy the dataset.
  dataset_destroy(out_of_range_dataset);
  // Return exit status.
  return exit_status;
}

/**
 * Test dataset_one_hot_encode().
 *
 * A NULL dataset must return NULL. One case encodes a one-row dataset of the
 * indices 1 and 2, with the output 0, over three tokens: each index becomes a
 * one-hot vector of three values. Another case encodes a value outside the
 * tokens: the encode must return NULL. The last check destroys a one-hot
 * dataset with no manual cleanup (see
 * check_one_hot_destroy_without_manual_cleanup()).
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_dataset_one_hot_encode_unit_tests() {
  // Show friendly message.
  printf("------------------- dataset_one_hot_encode(x, x) -------------------\n");
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // A NULL dataset: the encode must return NULL.
  if (dataset_one_hot_encode(NULL, 3) != NULL) {
    printf("[Failed] dataset_one_hot_encode(NULL, x) failed: expected NULL.\n");
    exit_status = EXIT_FAILURE;
  } else {
    printf("[Passed] dataset_one_hot_encode(NULL, x) is NULL.\n");
  }
  // The integer dataset: 1 and 2 as inputs, 0 as output.
  const int raw_inputs[] = {1, 2};
  struct dataset *int_dataset = create_test_dataset(raw_inputs, 2, 0);
  if (int_dataset == NULL) {
    printf("[Failed] dataset_one_hot_encode(): the test dataset could not be created.\n");
    printf("\n");
    return EXIT_FAILURE;
  }
  // One-hot encode the indices over three tokens.
  struct dataset *one_hot_dataset = dataset_one_hot_encode(int_dataset, 3);
  if (one_hot_dataset == NULL) {
    printf("[Failed] dataset_one_hot_encode(x, x) failed: expected the encoded dataset.\n");
    dataset_destroy(int_dataset);
    printf("\n");
    return EXIT_FAILURE;
  }
  printf("[Passed] dataset_one_hot_encode(x, x) encodes the dataset.\n");
  // The encoded dataset must hold the one encoded row.
  struct data_row *encoded_row = NULL;
  if (one_hot_dataset->size == 1 && one_hot_dataset->iterator != NULL) {
    encoded_row = one_hot_dataset->iterator;
    printf("[Passed] The encoded dataset holds the one row.\n");
  } else {
    printf("[Failed] The encoded dataset failed: expected 1 row, got %d.\n", one_hot_dataset->size);
    exit_status = EXIT_FAILURE;
  }
  if (encoded_row != NULL) {
    if (check_one_hot_encoded_inputs(encoded_row) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
    if (check_one_hot_encoded_output(encoded_row) == EXIT_FAILURE) {
      exit_status = EXIT_FAILURE;
    }
  }
  // Destroy the datasets: the entries' destroy path must free the one-hot
  // vectors and their items, so no manual cleanup is needed here.
  dataset_destroy(one_hot_dataset);
  dataset_destroy(int_dataset);
  // A value outside the tokens: the encode must return NULL.
  if (check_one_hot_out_of_range_value() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // A one-hot dataset destroyed with no manual cleanup at all: Valgrind's
  // Memcheck and LeakSanitizer watch this path.
  if (check_one_hot_destroy_without_manual_cleanup() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * Run the unit tests of the data entry functions.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all the tests pass, otherwise EXIT_FAILURE.
 */
static int run_data_entry_unit_tests() {
  // The exit status of the tests below.
  int exit_status = EXIT_SUCCESS;
  // Test the data entry functions.
  if (run_data_entry_create_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_data_entry_create_int_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_data_entry_destroy_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Return exit status.
  return exit_status;
}

/**
 * Run the unit tests of the data entries functions.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all the tests pass, otherwise EXIT_FAILURE.
 */
static int run_data_entries_unit_tests() {
  // The exit status of the tests below.
  int exit_status = EXIT_SUCCESS;
  // Test the data entries functions.
  if (run_data_entries_create_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_data_entries_destroy_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Return exit status.
  return exit_status;
}

/**
 * Run the unit tests of the data row functions.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all the tests pass, otherwise EXIT_FAILURE.
 */
static int run_data_row_unit_tests() {
  // The exit status of the tests below.
  int exit_status = EXIT_SUCCESS;
  // Test the data row functions.
  if (run_data_row_create_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_data_row_destroy_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Return exit status.
  return exit_status;
}

/**
 * Run the unit tests of the dataset's own functions: create, destroy and
 * append_row.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all the tests pass, otherwise EXIT_FAILURE.
 */
static int run_dataset_operations_unit_tests() {
  // The exit status of the tests below.
  int exit_status = EXIT_SUCCESS;
  // Test the dataset functions.
  if (run_dataset_create_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_dataset_destroy_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_dataset_append_row_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Return exit status.
  return exit_status;
}

/**
 * Run the unit tests of the print functions.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all the tests pass, otherwise EXIT_FAILURE.
 */
static int run_print_unit_tests() {
  // The exit status of the tests below.
  int exit_status = EXIT_SUCCESS;
  // Test the print functions.
  if (run_data_entry_print_int_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_data_entry_print_string_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_data_entry_print_vector_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_data_entries_print_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_dataset_print_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Return exit status.
  return exit_status;
}

/**
 * Run the unit tests of the encoding functions.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all the tests pass, otherwise EXIT_FAILURE.
 */
static int run_encoding_unit_tests() {
  // The exit status of the tests below.
  int exit_status = EXIT_SUCCESS;
  // Test the encoding functions.
  if (run_dataset_encode_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_dataset_int_encode_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_dataset_string_encode_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_dataset_one_hot_encode_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Return exit status.
  return exit_status;
}

/**
 * {@inheritdoc}
 */
int run_dataset_unit_tests() {
  // Show friendly message.
  printf("=================== dataset unit tests ===================\n");
  // The exit status of the tests below.
  int exit_status = EXIT_SUCCESS;
  if (run_data_entry_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_data_entries_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_data_row_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_dataset_operations_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_print_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (run_encoding_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Return exit status.
  return exit_status;
}
