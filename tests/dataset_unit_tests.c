#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include <strutils.h>
#include <matrixmath.h>
#include "../include/dataset.h"
#include "dataset_unit_tests.h"
#include "malloc_wrapper.h"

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
 * @param const struct data_entry *entry
 *   The entry to encode; it holds an integer value.
 * @param const char *tokens
 *   Unused by this encoder.
 * @param int tokens_size
 *   Unused by this encoder.
 *
 * @return struct data_entries*
 *   The encoded entry in a new collection, or NULL on failure.
 */
static struct data_entries *encode_entry_add_one(const struct data_entry *entry, const char *tokens, int tokens_size) {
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
static int run_data_entry_create_unit_tests(void) {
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
static int run_data_entry_create_int_unit_tests(void) {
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
static int run_data_entry_destroy_unit_tests(void) {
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
 * Check that data_entries_create() still creates a collection for a size of
 * zero: the create refuses only negative sizes.
 *
 * The collection must hold the size zero and no entries array.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the case passes, otherwise EXIT_FAILURE.
 */
static int check_data_entries_create_zero_size(void) {
  // Create the empty collection.
  struct data_entries *entries = data_entries_create(0);
  if (entries == NULL) {
    printf("[Failed] data_entries_create(0) failed: the empty collection could not be created.\n");
    return EXIT_FAILURE;
  }
  // The collection must hold the requested size, and no array.
  if (entries->size != 0 || entries->entries != NULL) {
    printf("[Failed] data_entries_create(0) failed: the size or the entries array is wrong.\n");
    data_entries_destroy(entries);
    return EXIT_FAILURE;
  }
  // Print success message.
  printf("[Passed] data_entries_create(0) holds an empty collection.\n");
  // Destroy the collection.
  data_entries_destroy(entries);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * The negative-size check needs the test build's malloc wrapper (see
 * tests/malloc_wrapper.c), which counts the allocation calls; every other
 * build compiles it away.
 */
#ifdef LIBDATASET_TEST_MALLOC_WRAPPER
/**
 * Check that data_entries_create() refuses a negative size with NULL and no
 * allocation call at all.
 *
 * The create takes an int size: a negative one becomes huge as a size_t, and
 * the allocation would fail by luck rather than by a check, so the refusal
 * must come before the first allocation. Each case counts the allocation
 * calls with the wrapper, and requires the count to stay 0.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int check_data_entries_create_negative_sizes(void) {
  // The exit status of the cases below.
  int exit_status = EXIT_SUCCESS;
  // The negative sizes to refuse, one row per case: one past zero and the
  // most negative int.
  const int negative_sizes[] = {-1, INT_MIN};
  // Calculate the number of cases to test.
  int num_cases = sizeof(negative_sizes) / sizeof(negative_sizes[0]);
  // Run every case.
  for (int i = 0; i < num_cases; i++) {
    const int size = negative_sizes[i];
    // Start counting the allocation calls, then create the collection.
    malloc_wrapper_reset();
    struct data_entries *entries = data_entries_create(size);
    // Read the call count before resetting the wrapper again.
    int allocation_count = malloc_wrapper_call_count();
    // Reset the counter, so no later check counts these calls.
    malloc_wrapper_reset();
    // The negative size must be refused with NULL.
    if (entries != NULL) {
      printf("[Failed] data_entries_create(%d) failed: the negative size returned a collection.\n", size);
      data_entries_destroy(entries);
      exit_status = EXIT_FAILURE;
    }
    // The refusal must come before any allocation: no call was made.
    if (allocation_count != 0) {
      printf("[Failed] data_entries_create(%d) failed: it made %d allocation call(s) before refusing.\n", size, allocation_count);
      exit_status = EXIT_FAILURE;
    }
    if (entries == NULL && allocation_count == 0) {
      // Print success message.
      printf("[Passed] data_entries_create(%d) returned NULL with no allocation call.\n", size);
    }
  }
  // Return exit status.
  return exit_status;
}
#endif

/**
 * Test data_entries_create().
 *
 * Each case creates a collection of a size: it must be created, hold the
 * requested size and its entries array, and every entry pointer must start at
 * NULL, so a partial destroy is safe. The zero-size check adds that a size of
 * zero still creates a collection, and the negative-size check adds that a
 * negative size is refused with NULL and no allocation call.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_data_entries_create_unit_tests(void) {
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
  // A size of zero must still create a collection.
  if (check_data_entries_create_zero_size() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
#ifdef LIBDATASET_TEST_MALLOC_WRAPPER
  // A negative size must be refused with NULL and no allocation call.
  if (check_data_entries_create_negative_sizes() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
#endif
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
static int run_data_entries_destroy_unit_tests(void) {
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
static int run_data_row_create_unit_tests(void) {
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
static int run_data_row_destroy_unit_tests(void) {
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
static int run_dataset_create_unit_tests(void) {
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
static int run_dataset_destroy_unit_tests(void) {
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
static int check_append_row_rejects_null(void) {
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
 * Append a row that must be refused, and check that nothing changes.
 *
 * @param const char *name
 *   Why the row must be refused.
 * @param struct dataset *data
 *   The dataset.
 * @param struct data_row *row
 *   The row.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the row is refused and neither the dataset nor the
 *   row changed, otherwise EXIT_FAILURE.
 */
static int check_refused_row(const char *name, struct dataset *data, struct data_row *row) {
  const struct dataset data_before = *data;
  const struct data_row row_before = *row;
  const int status = dataset_append_row(data, row);
  const int dataset_changed = (data->size != data_before.size || data->iterator != data_before.iterator || data->last != data_before.last);
  const int row_changed = (row->previous != row_before.previous || row->next != row_before.next);
  // Put the links back: a row that follows itself could not be destroyed.
  *data = data_before;
  *row = row_before;
  if (status != -1 || dataset_changed != 0 || row_changed != 0) {
    printf("[Failed] dataset_append_row() of %s returned %d; expected -1 and no change.\n", name, status);
    return EXIT_FAILURE;
  }
  printf("[Passed] dataset_append_row() of %s is -1, and nothing changes.\n", name);
  return EXIT_SUCCESS;
}

/**
 * Check that dataset_append_row() refuses a row that is in a dataset already,
 * and any row when the count of the rows can't grow.
 *
 * @return int
 *   Returns EXIT_SUCCESS if every row is refused, otherwise EXIT_FAILURE.
 */
static int check_append_row_refuses_rows(void) {
  // Two empty datasets on the stack, and two rows.
  struct dataset data = {.size = 0, .iterator = NULL, .last = NULL};
  struct dataset other_data = {.size = 0, .iterator = NULL, .last = NULL};
  struct data_row *rows[] = {data_row_create(), data_row_create()};
  if (rows[0] == NULL || rows[1] == NULL) {
    printf("[Failed] dataset_append_row(): the refused rows could not be created.\n");
    data_row_destroy(rows[0]);
    data_row_destroy(rows[1]);
    return EXIT_FAILURE;
  }
  int exit_status = EXIT_SUCCESS;
  // The count is full. The row stays free for the next steps.
  data.size = INT_MAX;
  if (check_refused_row("one more row than an int counts", &data, rows[0]) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  data.size = 0;
  // The only row of the dataset has no neighbours yet.
  const int first_status = dataset_append_row(&data, rows[0]);
  if (check_refused_row("the only row", &data, rows[0]) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // With two rows, the first one has a next row and the last one a previous one.
  const int second_status = dataset_append_row(&data, rows[1]);
  if (first_status != 0 || second_status != 0) {
    printf("[Failed] dataset_append_row() refused a new row.\n");
    exit_status = EXIT_FAILURE;
  }
  if (check_refused_row("the first of two rows", &data, rows[0]) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_refused_row("the last of two rows", &data, rows[1]) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Another dataset must refuse them too.
  if (check_refused_row("the first row of another dataset", &other_data, rows[0]) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_refused_row("the last row of another dataset", &other_data, rows[1]) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  data_row_destroy(rows[0]);
  data_row_destroy(rows[1]);
  return exit_status;
}

/**
 * Test dataset_append_row().
 *
 * The function must reject a NULL dataset or row (see
 * check_append_row_rejects_null()), and a row that it can't append (see
 * check_append_row_refuses_rows()). The first row becomes the first and the
 * last row; the second row links after the first; the size grows by one and
 * the iterator keeps pointing at the first row.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_dataset_append_row_unit_tests(void) {
  // Show friendly message.
  printf("------------------- dataset_append_row(x, x) -------------------\n");
  // The exit status of the NULL cases below.
  int exit_status = check_append_row_rejects_null();
  if (check_append_row_refuses_rows() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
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
 * Check that dataset_encode() refuses a missing dataset and a missing encoder.
 *
 * @return int
 *   Returns EXIT_SUCCESS if both give NULL, otherwise EXIT_FAILURE.
 */
static int check_encode_refuses_null(void) {
  int exit_status = EXIT_SUCCESS;
  if (dataset_encode(NULL, NULL, 0, &encode_entry_add_one) != NULL) {
    printf("[Failed] dataset_encode(NULL, x, x, x) failed: expected NULL.\n");
    exit_status = EXIT_FAILURE;
  } else {
    printf("[Passed] dataset_encode(NULL, x, x, x) is NULL.\n");
  }
  // With a row to encode, a missing encoder would be called.
  const int inputs[] = {2, 3};
  struct dataset *data = create_test_dataset(inputs, 2, 5);
  if (data == NULL) {
    printf("[Failed] dataset_encode(): the test dataset could not be created.\n");
    return EXIT_FAILURE;
  }
  if (dataset_encode(data, NULL, 0, NULL) != NULL) {
    printf("[Failed] dataset_encode(x, x, x, NULL) failed: expected NULL.\n");
    exit_status = EXIT_FAILURE;
  } else {
    printf("[Passed] dataset_encode(x, x, x, NULL) is NULL.\n");
  }
  dataset_destroy(data);
  return exit_status;
}

/**
 * Check that dataset_encode() refuses a row without inputs or without outputs.
 *
 * @return int
 *   Returns EXIT_SUCCESS if each such row gives NULL, otherwise EXIT_FAILURE.
 */
static int check_encode_refuses_incomplete_rows(void) {
  const char *names[] = {"no inputs", "no outputs", "no inputs and no outputs"};
  const int without_inputs[] = {1, 0, 1};
  const int without_outputs[] = {0, 1, 1};
  const size_t case_count = sizeof(names) / sizeof(names[0]);
  int exit_status = EXIT_SUCCESS;
  for (size_t i = 0; i < case_count; i++) {
    const int inputs[] = {2, 3};
    struct dataset *data = create_test_dataset(inputs, 2, 5);
    if (data == NULL) {
      printf("[Failed] dataset_encode(): the test dataset could not be created.\n");
      return EXIT_FAILURE;
    }
    // Take the collections away.
    if (without_inputs[i] == 1) {
      data_entries_destroy(data->iterator->inputs);
      data->iterator->inputs = NULL;
    }
    if (without_outputs[i] == 1) {
      data_entries_destroy(data->iterator->outputs);
      data->iterator->outputs = NULL;
    }
    struct dataset *encoded_dataset = dataset_encode(data, NULL, 0, &encode_entry_add_one);
    if (encoded_dataset != NULL) {
      printf("[Failed] dataset_encode() of a row with %s failed: expected NULL.\n", names[i]);
      exit_status = EXIT_FAILURE;
    } else {
      printf("[Passed] dataset_encode() of a row with %s is NULL.\n", names[i]);
    }
    dataset_destroy(encoded_dataset);
    dataset_destroy(data);
  }
  return exit_status;
}

/**
 * Check that dataset_encode() encodes a row of two empty collections.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the encoded row has two empty collections, otherwise
 *   EXIT_FAILURE.
 */
static int check_encode_of_empty_collections(void) {
  struct dataset *data = dataset_create();
  struct data_row *row = data_row_create();
  const int status = dataset_append_row(data, row);
  if (status != 0) {
    printf("[Failed] dataset_encode(): the row for the empty collections could not be created.\n");
    data_row_destroy(row);
    dataset_destroy(data);
    return EXIT_FAILURE;
  }
  row->inputs = data_entries_create(0);
  row->outputs = data_entries_create(0);
  struct dataset *encoded_dataset = dataset_encode(data, NULL, 0, &encode_entry_add_one);
  int exit_status = EXIT_FAILURE;
  if (encoded_dataset != NULL && encoded_dataset->size == 1) {
    // Look at the two collections of the one row.
    const struct data_entries *inputs = encoded_dataset->iterator->inputs;
    const struct data_entries *outputs = encoded_dataset->iterator->outputs;
    if (inputs != NULL && outputs != NULL && inputs->size + outputs->size == 0) {
      exit_status = EXIT_SUCCESS;
    }
  }
  printf("[%s] dataset_encode() of empty collections gives empty collections.\n", (exit_status == EXIT_SUCCESS) ? "Passed" : "Failed");
  dataset_destroy(encoded_dataset);
  dataset_destroy(data);
  return exit_status;
}

/**
 * Test dataset_encode().
 *
 * A NULL dataset, a NULL encoder and a row without inputs or outputs must return
 * NULL, and empty collections stay empty. The other case encodes a one-row dataset
 * with the test encoder, which adds one to every value: the encoded dataset
 * must hold the one row with the encoded inputs and output.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int run_dataset_encode_unit_tests(void) {
  // Show friendly message.
  printf("------------------- dataset_encode(x, x, x, x) -------------------\n");
  // The exit status of the cases below. A NULL dataset or encoder comes first.
  int exit_status = check_encode_refuses_null();
  // Rows without a collection, and rows with empty ones.
  if (check_encode_refuses_incomplete_rows() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_encode_of_empty_collections() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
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
static int run_dataset_int_encode_unit_tests(void) {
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
static int run_dataset_string_encode_unit_tests(void) {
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
 * Tell whether a vector holds the three values expected of it.
 *
 * @param struct vector *vector
 *   The vector, or NULL.
 * @param const int *expected_values
 *   The three values.
 *
 * @return int
 *   Returns 1 when the vector has three items and they are the values,
 *   otherwise 0.
 */
static int vector_holds_values(struct vector *vector, const int *expected_values) {
  if (vector == NULL || vector->capacity != 3) {
    return 0;
  }
  for (int i = 0; i < 3; i++) {
    double *value = vector_get(vector, i);
    if (value == NULL || *value != expected_values[i]) {
      return 0;
    }
  }
  return 1;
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
    int first_ok = vector_holds_values(first_vector, expected_first_vector);
    int second_ok = vector_holds_values(second_vector, expected_second_vector);
    if (first_ok == 0 || second_ok == 0) {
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
    int output_ok = vector_holds_values(output_vector, expected_output_vector);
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
 * Check the row of the dataset dataset_one_hot_encode() produced.
 *
 * @param struct data_row *encoded_row
 *   The encoded row to check.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all checks pass, otherwise EXIT_FAILURE.
 */
static int check_one_hot_encoded_dataset_row(struct data_row *encoded_row) {
  int exit_status = check_one_hot_encoded_inputs(encoded_row);
  if (check_one_hot_encoded_output(encoded_row) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Return exit status.
  return exit_status;
}

/**
 * Check that dataset_one_hot_encode() returns NULL for a value that has no place
 * among the tokens, and for a token count that leaves no place at all.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int check_one_hot_out_of_range_value(void) {
  const int values[] = {3, -1, 0, 0};
  const int token_counts[] = {3, 3, 0, -1};
  int exit_status = EXIT_SUCCESS;
  for (int i = 0; i < 4; i++) {
    // The output fits whenever there is a token, so only the input can fail.
    struct dataset *int_dataset = create_test_dataset(&values[i], 1, 0);
    if (int_dataset == NULL) {
      printf("[Failed] dataset_one_hot_encode(): the test dataset could not be created.\n");
      return EXIT_FAILURE;
    }
    struct dataset *one_hot_dataset = dataset_one_hot_encode(int_dataset, token_counts[i]);
    if (one_hot_dataset != NULL) {
      printf("[Failed] dataset_one_hot_encode() of %d over %d tokens failed: expected NULL.\n", values[i], token_counts[i]);
      exit_status = EXIT_FAILURE;
    } else {
      printf("[Passed] dataset_one_hot_encode() of %d over %d tokens is NULL.\n", values[i], token_counts[i]);
    }
    dataset_destroy(one_hot_dataset);
    dataset_destroy(int_dataset);
  }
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
static int run_dataset_one_hot_encode_unit_tests(void) {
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
    if (check_one_hot_encoded_dataset_row(encoded_row) == EXIT_FAILURE) {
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
 * Encode a dataset of strings, with the ten digits as the tokens.
 *
 * @param const struct dataset *string_dataset
 *   The dataset to encode.
 *
 * @return struct dataset*
 *   What dataset_int_encode() returns.
 */
static struct dataset *encode_with_digits(const struct dataset *string_dataset) {
  char digits[] = "0123456789";
  int digit_count = (int)strlen(digits);
  return dataset_int_encode(string_dataset, digits, digit_count);
}

/**
 * One-hot encode a dataset of indices, over three tokens.
 *
 * @param const struct dataset *int_dataset
 *   The dataset to encode.
 *
 * @return struct dataset*
 *   What dataset_one_hot_encode() returns.
 */
static struct dataset *encode_over_three_tokens(const struct dataset *int_dataset) {
  return dataset_one_hot_encode(int_dataset, 3);
}

/**
 * Check that an encoder refuses a dataset in which an entry lacks its value, and
 * then one in which the whole entry is missing.
 *
 * @param const char *encoder_name
 *   The name of the encoder, for the report.
 * @param struct dataset *raw_dataset
 *   A dataset of one row, whose first input is taken away. It is destroyed.
 * @param struct dataset *(*encode)(const struct dataset *)
 *   The encoder.
 *
 * @return int
 *   Returns EXIT_SUCCESS if both are refused, otherwise EXIT_FAILURE.
 */
static int check_encoder_refuses_missing_entries(const char *encoder_name, struct dataset *raw_dataset, struct dataset *(*encode)(const struct dataset *)) {
  const char *names[] = {"an entry without a value", "a slot without an entry"};
  int exit_status = EXIT_SUCCESS;
  if (raw_dataset == NULL) {
    printf("[Failed] %s(): the test dataset could not be created.\n", encoder_name);
    return EXIT_FAILURE;
  }
  struct data_entry **first_slot = &raw_dataset->iterator->inputs->entries[0];
  for (int i = 0; i < 2; i++) {
    if (i == 0) {
      free((*first_slot)->data);
      (*first_slot)->data = NULL;
    } else {
      data_entry_destroy(*first_slot);
      *first_slot = NULL;
    }
    struct dataset *encoded_dataset = encode(raw_dataset);
    if (encoded_dataset != NULL) {
      printf("[Failed] %s() with %s failed: expected NULL.\n", encoder_name, names[i]);
      exit_status = EXIT_FAILURE;
    } else {
      printf("[Passed] %s() with %s is NULL.\n", encoder_name, names[i]);
    }
    dataset_destroy(encoded_dataset);
  }
  dataset_destroy(raw_dataset);
  return exit_status;
}

/**
 * Check that dataset_int_encode() gives -1 for each character that isn't in the
 * tokens, and for every character when there are no tokens.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all cases pass, otherwise EXIT_FAILURE.
 */
static int check_int_encode_unknown_characters(void) {
  // The third character stands behind the two that count.
  char tokens[] = "01x";
  const char *names[] = {"a character outside the tokens", "a token count of 0", "missing tokens"};
  char *token_sets[] = {tokens, tokens, NULL};
  const int token_counts[] = {2, 0, 2};
  const int expected[][3] = {{0, -1, 1}, {-1, -1, -1}, {-1, -1, -1}};
  const char *strings[] = {"0x1"};
  struct dataset *string_dataset = create_test_string_dataset(strings, 1, "0");
  int exit_status = EXIT_SUCCESS;
  for (int i = 0; i < 3; i++) {
    struct dataset *encoded_dataset = dataset_int_encode(string_dataset, token_sets[i], token_counts[i]);
    if (encoded_dataset == NULL || encoded_dataset->iterator->inputs->size != 3) {
      printf("[Failed] dataset_int_encode() with %s failed: expected 3 entries.\n", names[i]);
      dataset_destroy(encoded_dataset);
      exit_status = EXIT_FAILURE;
      continue;
    }
    // Compare the three numbers.
    int wrong_count = 0;
    for (int j = 0; j < 3; j++) {
      const int *number = (const int *)encoded_dataset->iterator->inputs->entries[j]->data;
      wrong_count += (*number != expected[i][j]);
    }
    if (wrong_count > 0) {
      printf("[Failed] dataset_int_encode() with %s failed: %d of 3 numbers are wrong.\n", names[i], wrong_count);
      exit_status = EXIT_FAILURE;
    } else {
      printf("[Passed] dataset_int_encode() with %s gives -1 for it.\n", names[i]);
    }
    dataset_destroy(encoded_dataset);
  }
  dataset_destroy(string_dataset);
  return exit_status;
}

/**
 * Check what the three encoders do with entries that they can't encode.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all checks pass, otherwise EXIT_FAILURE.
 */
static int run_encoder_refusals_unit_tests(void) {
  // Show friendly message.
  printf("------------------- encoders: entries that can't be encoded -------------------\n");
  const char *strings[] = {"012", "9"};
  const int numbers[] = {1, 2};
  struct dataset *string_dataset = create_test_string_dataset(strings, 2, "5");
  struct dataset *number_dataset = create_test_dataset(numbers, 2, 0);
  struct dataset *index_dataset = create_test_dataset(numbers, 2, 0);
  int exit_status = EXIT_SUCCESS;
  if (check_encoder_refuses_missing_entries("dataset_int_encode", string_dataset, encode_with_digits) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_encoder_refuses_missing_entries("dataset_string_encode", number_dataset, dataset_string_encode) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_encoder_refuses_missing_entries("dataset_one_hot_encode", index_dataset, encode_over_three_tokens) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_int_encode_unknown_characters() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  printf("\n");
  // Return exit status.
  return exit_status;
}

/**
 * The encoder failure checks need the test build's malloc wrapper (see
 * tests/malloc_wrapper.c), which counts the allocation calls and can fail one
 * of them; every other build compiles them away.
 */
#ifdef LIBDATASET_TEST_MALLOC_WRAPPER

/**
 * Fail each allocation of an encoder in turn, and require NULL each time.
 *
 * These are this library's own allocations: the wrapper can't fail those that
 * st_itos() and vector_create() make, inside other shared libraries.
 *
 * With no failure, the encoder must then still return the complete dataset:
 * the failed runs left the raw dataset as it was. Valgrind and the sanitizers
 * watch these runs for leaks.
 *
 * @param const char *encoder_name
 *   The encoder's name, for the messages.
 * @param struct dataset *raw_dataset
 *   The dataset to encode, of one row.
 * @param struct dataset *(*encode)(const struct dataset *)
 *   The encoder.
 * @param int (*check_row)(struct data_row *)
 *   The check of the encoded row.
 *
 * @return int
 *   Returns EXIT_SUCCESS if the checks pass, otherwise EXIT_FAILURE.
 */
static int check_encoder_allocation_failures(const char *encoder_name, struct dataset *raw_dataset, struct dataset *(*encode)(const struct dataset *), int (*check_row)(struct data_row *)) {
  int exit_status = EXIT_SUCCESS;
  // Count the calls of one encode. With none, nothing below would be tested.
  malloc_wrapper_reset();
  struct dataset *encoded_dataset = encode(raw_dataset);
  int allocation_count = malloc_wrapper_call_count();
  dataset_destroy(encoded_dataset);
  if (allocation_count == 0) {
    printf("[Failed] %s() allocated nothing: expected at least one call to fail.\n", encoder_name);
    exit_status = EXIT_FAILURE;
  }
  // Fail each of those calls in turn.
  for (int failed_call = 1; failed_call <= allocation_count; failed_call++) {
    malloc_wrapper_reset();
    malloc_wrapper_fail_call_number(failed_call);
    encoded_dataset = encode(raw_dataset);
    malloc_wrapper_reset();
    if (encoded_dataset != NULL) {
      printf("[Failed] %s() returned a dataset when its allocation %d of %d failed: expected NULL.\n", encoder_name, failed_call, allocation_count);
      dataset_destroy(encoded_dataset);
      exit_status = EXIT_FAILURE;
    }
  }
  // Encode once more, with no failure.
  encoded_dataset = encode(raw_dataset);
  if (encoded_dataset == NULL || encoded_dataset->size != 1) {
    printf("[Failed] %s() failed after the failed allocations: expected a dataset of 1 row.\n", encoder_name);
    exit_status = EXIT_FAILURE;
  } else if (check_row(encoded_dataset->iterator) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  dataset_destroy(encoded_dataset);
  if (exit_status == EXIT_SUCCESS) {
    printf("[Passed] %s() returns NULL when any of its %d allocations fails.\n", encoder_name, allocation_count);
  }
  // Return exit status.
  return exit_status;
}

/**
 * Check that the three encoders return NULL when memory runs out partway.
 *
 * Each encoder gets the dataset of its own unit tests above, so the same row
 * checks apply.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all checks pass, otherwise EXIT_FAILURE.
 */
static int run_encoder_allocation_failures_unit_tests(void) {
  // Show friendly message.
  printf("------------------- encoders: memory running out -------------------\n");
  // Initialize the exit status.
  int exit_status = EXIT_SUCCESS;
  // Create the raw datasets. A missing one fails its check: an encoder given
  // NULL allocates nothing.
  const char *strings[] = {"012", "9"};
  const int numbers[] = {42, 7};
  const int indices[] = {1, 2};
  struct dataset *string_dataset = create_test_string_dataset(strings, 2, "5");
  struct dataset *number_dataset = create_test_dataset(numbers, 2, 49);
  struct dataset *index_dataset = create_test_dataset(indices, 2, 0);
  // Check each encoder.
  if (check_encoder_allocation_failures("dataset_int_encode", string_dataset, encode_with_digits, check_int_encoded_dataset_row) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_encoder_allocation_failures("dataset_string_encode", number_dataset, dataset_string_encode, check_string_encoded_dataset_row) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  if (check_encoder_allocation_failures("dataset_one_hot_encode", index_dataset, encode_over_three_tokens, check_one_hot_encoded_dataset_row) == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Destroy the datasets.
  dataset_destroy(string_dataset);
  dataset_destroy(number_dataset);
  dataset_destroy(index_dataset);
  printf("\n");
  // Return exit status.
  return exit_status;
}

#endif // LIBDATASET_TEST_MALLOC_WRAPPER

/**
 * Run the unit tests of the data entry functions.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all the tests pass, otherwise EXIT_FAILURE.
 */
static int run_data_entry_unit_tests(void) {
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
static int run_data_entries_unit_tests(void) {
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
static int run_data_row_unit_tests(void) {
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
static int run_dataset_operations_unit_tests(void) {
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
 * Run the unit tests of the encoding functions.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all the tests pass, otherwise EXIT_FAILURE.
 */
static int run_encoding_unit_tests(void) {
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
  if (run_encoder_refusals_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
#ifdef LIBDATASET_TEST_MALLOC_WRAPPER
  // Each encoder must return NULL when one of its allocations fails.
  if (run_encoder_allocation_failures_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
#endif
  // Return exit status.
  return exit_status;
}

/** {@inheritdoc} */
int run_dataset_unit_tests(void) {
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
  if (run_encoding_unit_tests() == EXIT_FAILURE) {
    exit_status = EXIT_FAILURE;
  }
  // Return exit status.
  return exit_status;
}
