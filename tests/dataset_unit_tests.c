#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <matrixmath.h>
#include <strutils.h>
#include <test.h>
#include "../include/dataset.h"
#include "dataset_unit_tests.h"

/**
 * Room for the name of a check: its text and some numbers.
 */
#define NAME_SIZE 128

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
      allocator_free(string_copy);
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
    allocator_free(output_copy);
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
 *   The encoded entry in a new collection. NULL with EDOM in errno, which the
 *   library never uses, when the entry has no value; NULL without memory.
 */
static struct data_entries *encode_entry_add_one(const struct data_entry *entry, const char *tokens, int tokens_size) {
  // This encoder needs neither the tokens nor their size.
  (void)tokens;
  (void)tokens_size;
  // Check the entry, as the library's encoders do.
  if (entry == NULL || entry->data == NULL) {
    errno = EDOM;
    return NULL;
  }
  // Read the integer value the entry holds.
  const int value = *(const int *)entry->data;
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
 *   The number of failed checks.
 */
static int run_data_entry_create_unit_tests(void) {
  // Show friendly message.
  printf("------------------- data_entry_create(x) -------------------\n");
  int failures = 0;
  // The values to store, one row per case: zero, a positive value and a
  // negative value.
  const int case_values[] = {0, 42, -7};
  // Calculate the number of cases to test.
  int num_cases = sizeof(case_values) / sizeof(case_values[0]);
  for (int i = 0; i < num_cases; i++) {
    // Allocate the value on the heap: the entry takes it over and frees it on
    // destroy, so the test must not give it a value on the stack.
    int *value = allocator_allocate(1, sizeof(int));
    if (value == NULL) {
      failures += unit_test_report("allocator_allocate()", 0, "there is no memory for the test value");
      continue;
    }
    *value = case_values[i];
    // Create the entry over the value: it must hold the value's pointer.
    struct data_entry *entry = data_entry_create(value);
    const int is_right = (entry != NULL && entry->data == value);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "the entry of %d holds the value's pointer", case_values[i]);
    failures += unit_test_report("data_entry_create()", is_right, name);
    if (entry == NULL) {
      allocator_free(value);
    }
    // Destroy the entry; it frees the value and the entry.
    data_entry_destroy(entry);
  }
  printf("\n");
  return failures;
}

/**
 * Test data_entry_create_int().
 *
 * Each case stores an integer in a new entry: the entry must be created and
 * must hold the value. The test destroys every entry; the sanitizer and
 * Valgrind runs check the frees.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_data_entry_create_int_unit_tests(void) {
  // Show friendly message.
  printf("------------------- data_entry_create_int(x) -------------------\n");
  int failures = 0;
  // The values to store, one row per case: zero, a positive value and a
  // negative value.
  const int case_values[] = {0, 42, -7};
  // Calculate the number of cases to test.
  int num_cases = sizeof(case_values) / sizeof(case_values[0]);
  for (int i = 0; i < num_cases; i++) {
    // Create the entry over the value.
    struct data_entry *entry = data_entry_create_int(case_values[i]);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "the entry of %d holds a value", case_values[i]);
    if (entry == NULL || entry->data == NULL) {
      failures += unit_test_report("data_entry_create_int()", 0, name);
    } else {
      // Read the stored value and check it.
      const int stored_value = *(int *)entry->data;
      snprintf(name, sizeof(name), "the entry of %d holds it (%d)", case_values[i], stored_value);
      failures += unit_test_report("data_entry_create_int()", stored_value == case_values[i], name);
    }
    // Destroy the entry; it frees the value and the entry.
    data_entry_destroy(entry);
  }
  printf("\n");
  return failures;
}

/**
 * Test data_entry_destroy().
 *
 * The destroy must return on a NULL entry, and it must free an entry created
 * both from an integer and over a heap value; the sanitizer and Valgrind runs
 * check the frees.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_data_entry_destroy_unit_tests(void) {
  // Show friendly message.
  printf("------------------- data_entry_destroy(x) -------------------\n");
  // A NULL entry: the destroy must return without failing.
  data_entry_destroy(NULL);
  int failures = unit_test_report("data_entry_destroy()", 1, "it returns for NULL");
  // An entry created from an integer: the destroy frees the value and the
  // entry.
  struct data_entry *int_entry = data_entry_create_int(42);
  const int is_created = (int_entry != NULL);
  data_entry_destroy(int_entry);
  failures += unit_test_report("data_entry_destroy()", is_created, "it destroys an entry and its value");
  // An entry created over a heap value: the same check for the other create.
  int *value = allocator_allocate(1, sizeof(int));
  if (value == NULL) {
    printf("\n");
    return failures + unit_test_report("allocator_allocate()", 0, "there is no memory for the test value");
  }
  *value = 7;
  struct data_entry *value_entry = data_entry_create(value);
  const int is_taken_over = (value_entry != NULL);
  if (value_entry == NULL) {
    allocator_free(value);
  }
  data_entry_destroy(value_entry);
  failures += unit_test_report("data_entry_destroy()", is_taken_over, "it destroys an entry and the value that it took over");
  printf("\n");
  return failures;
}

/**
 * Check that data_entries_create() still creates a collection for a size of
 * zero: the create refuses only negative sizes.
 *
 * The collection must hold the size zero and no entries array.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_data_entries_create_zero_size(void) {
  // Create the empty collection.
  struct data_entries *entries = data_entries_create(0);
  // The collection must hold the requested size, and no array.
  const int is_right = (entries != NULL && entries->size == 0 && entries->entries == NULL);
  data_entries_destroy(entries);
  return unit_test_report("data_entries_create()", is_right, "the size 0 gives an empty collection without an array");
}

/**
 * Tell whether a new collection has its size and an array, and whether every
 * entry pointer in it is NULL.
 *
 * @param const struct data_entries *entries
 *   The collection, or NULL.
 * @param const int size
 *   The size that is expected, at least 1.
 *
 * @return int
 *   Returns 1 when all of this holds, otherwise 0.
 */
static int data_entries_are_new(const struct data_entries *entries, const int size) {
  if (entries == NULL || entries->size != size || entries->entries == NULL) {
    return 0;
  }
  for (int i = 0; i < size; i++) {
    if (entries->entries[i] != NULL) {
      return 0;
    }
  }
  return 1;
}

/**
 * Test data_entries_create().
 *
 * Each case creates a collection of a size: it must be created, hold the
 * requested size and its entries array, and every entry pointer must start at
 * NULL, so a partial destroy is safe. The zero-size check adds that a size of
 * zero still creates a collection.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_data_entries_create_unit_tests(void) {
  // Show friendly message.
  printf("------------------- data_entries_create(x) -------------------\n");
  int failures = 0;
  // The sizes to create, one row per case: the smallest size and two typical
  // sizes.
  const int case_sizes[] = {1, 3, 5};
  // Calculate the number of cases to test.
  int num_cases = sizeof(case_sizes) / sizeof(case_sizes[0]);
  for (int i = 0; i < num_cases; i++) {
    const int size = case_sizes[i];
    struct data_entries *entries = data_entries_create(size);
    const int is_new = data_entries_are_new(entries, size);
    data_entries_destroy(entries);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "the size %d gives as many NULL entry pointers", size);
    failures += unit_test_report("data_entries_create()", is_new, name);
  }
  // A size of zero must still create a collection.
  failures += check_data_entries_create_zero_size();
  printf("\n");
  return failures;
}

/**
 * Test data_entries_destroy().
 *
 * The destroy must return on a NULL collection, and it must free a collection
 * that holds entries and a NULL slot; the sanitizer and Valgrind runs check
 * the frees.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_data_entries_destroy_unit_tests(void) {
  // Show friendly message.
  printf("------------------- data_entries_destroy(x) -------------------\n");
  // A NULL collection: the destroy must return without failing.
  data_entries_destroy(NULL);
  int failures = unit_test_report("data_entries_destroy()", 1, "it returns for NULL");
  // A collection with entries and a NULL slot: the destroy frees the entries
  // it holds and skips the NULL slot.
  struct data_entries *entries = data_entries_create(3);
  if (entries == NULL) {
    failures += unit_test_report("data_entries_create()", 0, "there is no collection to destroy");
  } else {
    // Fill the first and the last slot; the middle slot stays NULL.
    entries->entries[0] = data_entry_create_int(1);
    entries->entries[2] = data_entry_create_int(3);
    const int is_filled = (entries->entries[0] != NULL && entries->entries[2] != NULL);
    data_entries_destroy(entries);
    failures += unit_test_report("data_entries_destroy()", is_filled, "it frees the collection and its entries, and skips a NULL slot");
  }
  printf("\n");
  return failures;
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
 *   The number of failed checks.
 */
static int run_data_row_create_unit_tests(void) {
  // Show friendly message.
  printf("------------------- data_row_create() -------------------\n");
  // A new row must hold no entries and no links.
  struct data_row *row = data_row_create();
  const int is_empty = (row != NULL && data_row_has_entries_or_links(row) == 0);
  data_row_destroy(row);
  const int failures = unit_test_report("data_row_create()", is_empty, "a new row has no entries and no links");
  printf("\n");
  return failures;
}

/**
 * Test data_row_destroy().
 *
 * The destroy must return on a NULL row, and it must free a fresh row and a
 * row with entries; the sanitizer and Valgrind runs check the frees.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_data_row_destroy_unit_tests(void) {
  // Show friendly message.
  printf("------------------- data_row_destroy(x) -------------------\n");
  // A NULL row: the destroy must return without failing.
  data_row_destroy(NULL);
  int failures = unit_test_report("data_row_destroy()", 1, "it returns for NULL");
  // A fresh row: the destroy frees the row.
  struct data_row *row = data_row_create();
  const int is_created = (row != NULL);
  data_row_destroy(row);
  failures += unit_test_report("data_row_destroy()", is_created, "it frees a new row");
  // A row with entries: the destroy frees the entries too.
  const int row_inputs[] = {1, 2};
  struct data_row *full_row = create_test_row(row_inputs, 2, 3);
  const int is_full = (full_row != NULL);
  data_row_destroy(full_row);
  failures += unit_test_report("data_row_destroy()", is_full, "it frees a row and its entries");
  printf("\n");
  return failures;
}

/**
 * Test dataset_create().
 *
 * The dataset must be created and must start empty: size 0, no first row and
 * no last row.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_dataset_create_unit_tests(void) {
  // Show friendly message.
  printf("------------------- dataset_create() -------------------\n");
  // A new dataset must hold no rows and no row pointers.
  struct dataset *data = dataset_create();
  if (data == NULL) {
    printf("\n");
    return unit_test_report("dataset_create()", 0, "a new dataset is empty");
  }
  const int is_empty = (data->size == 0 && data->iterator == NULL && data->last == NULL);
  dataset_destroy(data);
  const int failures = unit_test_report("dataset_create()", is_empty, "a new dataset is empty");
  printf("\n");
  return failures;
}

/**
 * Test dataset_destroy().
 *
 * The destroy must return on a NULL dataset, and it must free an empty
 * dataset and a dataset with a row; the sanitizer and Valgrind runs check the
 * frees.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_dataset_destroy_unit_tests(void) {
  // Show friendly message.
  printf("------------------- dataset_destroy(x) -------------------\n");
  // A NULL dataset: the destroy must return without failing.
  dataset_destroy(NULL);
  int failures = unit_test_report("dataset_destroy()", 1, "it returns for NULL");
  // An empty dataset: the destroy frees the dataset.
  struct dataset *data = dataset_create();
  const int is_created = (data != NULL);
  dataset_destroy(data);
  failures += unit_test_report("dataset_destroy()", is_created, "it frees an empty dataset");
  // A dataset with a row: the destroy frees the row and its entries.
  const int row_inputs[] = {1, 2};
  struct dataset *full_data = create_test_dataset(row_inputs, 2, 3);
  const int is_full = (full_data != NULL);
  dataset_destroy(full_data);
  failures += unit_test_report("dataset_destroy()", is_full, "it frees a dataset, its rows and their entries");
  printf("\n");
  return failures;
}

/**
 * Check that dataset_append_row() rejects a NULL dataset or a NULL row.
 *
 * Each call must return -1 and change nothing.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_append_row_rejects_null(void) {
  // A NULL dataset with a NULL row.
  const int status_of_none = dataset_append_row(NULL, NULL);
  int failures = unit_test_report("dataset_append_row()", status_of_none == -1, "NULL and NULL give -1");
  // A row and a dataset for the next two calls.
  struct data_row *row = data_row_create();
  struct dataset *data = dataset_create();
  if (row == NULL || data == NULL) {
    data_row_destroy(row);
    dataset_destroy(data);
    return failures + unit_test_report("dataset_append_row()", 0, "there is no row or no dataset for the test");
  }
  // A NULL dataset with a row.
  const int status_of_row = dataset_append_row(NULL, row);
  failures += unit_test_report("dataset_append_row()", status_of_row == -1, "a row without a dataset gives -1");
  // A dataset with a NULL row.
  const int status_of_dataset = dataset_append_row(data, NULL);
  failures += unit_test_report("dataset_append_row()", status_of_dataset == -1, "a dataset without a row gives -1");
  // Clean up: the dataset is still empty.
  dataset_destroy(data);
  data_row_destroy(row);
  return failures;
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
 *   The number of failed checks.
 */
static int check_dataset_after_first_append(struct dataset *data, struct data_row *first_row) {
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "after the first row the size is 1 (%d)", data->size);
  int failures = unit_test_report("dataset_append_row()", data->size == 1, name);
  const int is_only_row = (data->iterator == first_row && data->last == first_row);
  failures += unit_test_report("dataset_append_row()", is_only_row, "the first row is the iterator's and the last one");
  return failures;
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
 *   The number of failed checks.
 */
static int check_dataset_after_second_append(struct dataset *data, struct data_row *first_row, struct data_row *second_row) {
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "after the second row the size is 2 (%d)", data->size);
  int failures = unit_test_report("dataset_append_row()", data->size == 2, name);
  failures += unit_test_report("dataset_append_row()", data->iterator == first_row, "the iterator still points at the first row");
  const int are_linked = (first_row->next == second_row && second_row->previous == first_row);
  failures += unit_test_report("dataset_append_row()", are_linked, "the rows link in the order they were appended");
  failures += unit_test_report("dataset_append_row()", data->last == second_row, "the last row is the row appended last");
  return failures;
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
 *   The number of failed checks.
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
  char check_name[NAME_SIZE];
  snprintf(check_name, sizeof(check_name), "%s gives -1 (%d), and nothing changes", name, status);
  return unit_test_report("dataset_append_row()", status == -1 && dataset_changed == 0 && row_changed == 0, check_name);
}

/**
 * Check that dataset_append_row() refuses a row that is in a dataset already,
 * and any row when the count of the rows can't grow.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_append_row_refuses_rows(void) {
  // Two empty datasets on the stack, and two rows.
  struct dataset data = {.size = 0, .iterator = NULL, .last = NULL};
  struct dataset other_data = {.size = 0, .iterator = NULL, .last = NULL};
  struct data_row *rows[] = {data_row_create(), data_row_create()};
  if (rows[0] == NULL || rows[1] == NULL) {
    data_row_destroy(rows[0]);
    data_row_destroy(rows[1]);
    return unit_test_report("data_row_create()", 0, "there are no rows to refuse");
  }
  // The count is full. The row stays free for the next steps.
  data.size = INT_MAX;
  int failures = check_refused_row("one more row than an int counts", &data, rows[0]);
  data.size = 0;
  // The only row of the dataset has no neighbours yet.
  const int first_status = dataset_append_row(&data, rows[0]);
  failures += check_refused_row("the only row", &data, rows[0]);
  // With two rows, the first one has a next row and the last one a previous one.
  const int second_status = dataset_append_row(&data, rows[1]);
  failures += unit_test_report("dataset_append_row()", first_status == 0 && second_status == 0, "two new rows are appended");
  failures += check_refused_row("the first of two rows", &data, rows[0]);
  failures += check_refused_row("the last of two rows", &data, rows[1]);
  // Another dataset must refuse them too.
  failures += check_refused_row("the first row of another dataset", &other_data, rows[0]);
  failures += check_refused_row("the last row of another dataset", &other_data, rows[1]);
  data_row_destroy(rows[0]);
  data_row_destroy(rows[1]);
  return failures;
}

/**
 * Append a new row to a dataset.
 *
 * @param struct dataset *data
 *   The dataset, or NULL.
 *
 * @return struct data_row*
 *   The row, which belongs to the dataset now, or NULL when it could not be
 *   appended.
 */
static struct data_row *append_new_row(struct dataset *data) {
  struct data_row *row = data_row_create();
  if (dataset_append_row(data, row) != 0) {
    data_row_destroy(row);
    return NULL;
  }
  return row;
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
 *   The number of failed checks.
 */
static int run_dataset_append_row_unit_tests(void) {
  // Show friendly message.
  printf("------------------- dataset_append_row(x, x) -------------------\n");
  int failures = check_append_row_rejects_null();
  failures += check_append_row_refuses_rows();
  // The first row becomes the first and the last row of the dataset.
  struct dataset *data = dataset_create();
  struct data_row *first_row = append_new_row(data);
  if (first_row == NULL) {
    failures += unit_test_report("dataset_append_row()", 0, "the first row is appended");
    dataset_destroy(data);
    printf("\n");
    return failures;
  }
  failures += check_dataset_after_first_append(data, first_row);
  // The second row links after the first.
  struct data_row *second_row = append_new_row(data);
  if (second_row == NULL) {
    failures += unit_test_report("dataset_append_row()", 0, "the second row is appended");
  } else {
    failures += check_dataset_after_second_append(data, first_row, second_row);
  }
  // Destroy the dataset; it frees the rows.
  dataset_destroy(data);
  printf("\n");
  return failures;
}

/**
 * Tell whether a collection holds the integers expected of it. It prints each
 * one that is wrong.
 *
 * @param const struct data_entries *entries
 *   The collection, or NULL.
 * @param const int *expected_values
 *   The integers.
 * @param const int count
 *   How many there are.
 *
 * @return int
 *   Returns 1 when the collection has this size and holds them, otherwise 0.
 */
static int entries_hold_integers(const struct data_entries *entries, const int *expected_values, const int count) {
  if (entries == NULL || entries->size != count) {
    return 0;
  }
  int wrong_count = 0;
  for (int i = 0; i < count; i++) {
    const int value = *(const int *)entries->entries[i]->data;
    if (value != expected_values[i]) {
      printf("  The entry %d holds %d instead of %d.\n", i, value, expected_values[i]);
      wrong_count++;
    }
  }
  return wrong_count == 0;
}

/**
 * Check a dataset that an encoder made: it must exist and hold one row, and the
 * row must be the right one. The dataset is destroyed.
 *
 * @param const char *encoder_name
 *   The encoder that is tested.
 * @param struct dataset *encoded_dataset
 *   The dataset, or NULL.
 * @param int (*check_row)(const struct data_row *encoded_row)
 *   Checks the row, and returns the number of failed checks.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_encoded_dataset(const char *encoder_name, struct dataset *encoded_dataset, int (*check_row)(const struct data_row *encoded_row)) {
  int failures = unit_test_report(encoder_name, encoded_dataset != NULL, "it encodes the dataset");
  if (encoded_dataset == NULL) {
    return failures;
  }
  // The encoded dataset must hold the one encoded row.
  const int has_one_row = (encoded_dataset->size == 1 && encoded_dataset->iterator != NULL);
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "the encoded dataset holds the one row (%d)", encoded_dataset->size);
  failures += unit_test_report(encoder_name, has_one_row, name);
  if (has_one_row == 1) {
    failures += check_row(encoded_dataset->iterator);
  }
  dataset_destroy(encoded_dataset);
  return failures;
}

/**
 * Check the row of the dataset dataset_encode() produced.
 *
 * The test encoder adds one to every value: the inputs must hold 3 and 4, one
 * more than the raw 2 and 3, and the output must hold 6, one more than the raw
 * 5.
 *
 * @param const struct data_row *encoded_row
 *   The encoded row to check.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_encoded_dataset_row(const struct data_row *encoded_row) {
  const int expected_inputs[] = {3, 4};
  const int expected_outputs[] = {6};
  const int inputs_are_right = entries_hold_integers(encoded_row->inputs, expected_inputs, 2);
  int failures = unit_test_report("dataset_encode()", inputs_are_right, "the inputs are 3 and 4, one more than the raw ones");
  const int outputs_are_right = entries_hold_integers(encoded_row->outputs, expected_outputs, 1);
  failures += unit_test_report("dataset_encode()", outputs_are_right, "the output is 6, one more than the raw one");
  return failures;
}

/**
 * Check that dataset_encode() refuses a missing dataset and a missing encoder.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_encode_refuses_null(void) {
  errno = 0;
  struct dataset *without_dataset = dataset_encode(NULL, NULL, 0, &encode_entry_add_one);
  const int first_reason = errno;
  int failures = unit_test_report("dataset_encode()", without_dataset == NULL && first_reason == EINVAL, "no dataset gives NULL and EINVAL");
  // With a row to encode, a missing encoder would be called.
  const int inputs[] = {2, 3};
  struct dataset *data = create_test_dataset(inputs, 2, 5);
  if (data == NULL) {
    return failures + unit_test_report("dataset_encode()", 0, "there is no dataset for the test");
  }
  errno = 0;
  struct dataset *without_encoder = dataset_encode(data, NULL, 0, NULL);
  const int second_reason = errno;
  failures += unit_test_report("dataset_encode()", without_encoder == NULL && second_reason == EINVAL, "no encoder gives NULL and EINVAL");
  dataset_destroy(data);
  return failures;
}

/**
 * Check that dataset_encode() refuses a row without inputs or without outputs.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_encode_refuses_incomplete_rows(void) {
  const char *names[] = {"no inputs", "no outputs", "no inputs and no outputs"};
  const int without_inputs[] = {1, 0, 1};
  const int without_outputs[] = {0, 1, 1};
  const size_t case_count = sizeof(names) / sizeof(names[0]);
  int failures = 0;
  for (size_t i = 0; i < case_count; i++) {
    const int inputs[] = {2, 3};
    struct dataset *data = create_test_dataset(inputs, 2, 5);
    if (data == NULL) {
      return failures + unit_test_report("dataset_encode()", 0, "there is no dataset for the test");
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
    errno = 0;
    struct dataset *encoded_dataset = dataset_encode(data, NULL, 0, &encode_entry_add_one);
    const int reason = errno;
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "a row with %s gives NULL and EINVAL (%d)", names[i], reason);
    failures += unit_test_report("dataset_encode()", encoded_dataset == NULL && reason == EINVAL, name);
    dataset_destroy(encoded_dataset);
    dataset_destroy(data);
  }
  return failures;
}

/**
 * Check that dataset_encode() encodes a row of two empty collections.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_encode_of_empty_collections(void) {
  struct dataset *data = dataset_create();
  struct data_row *row = data_row_create();
  const int status = dataset_append_row(data, row);
  if (status != 0) {
    data_row_destroy(row);
    dataset_destroy(data);
    return unit_test_report("dataset_encode()", 0, "there is no row for the empty collections");
  }
  row->inputs = data_entries_create(0);
  row->outputs = data_entries_create(0);
  struct dataset *encoded_dataset = dataset_encode(data, NULL, 0, &encode_entry_add_one);
  int is_empty = 0;
  if (encoded_dataset != NULL && encoded_dataset->size == 1) {
    // Look at the two collections of the one row.
    const struct data_entries *inputs = encoded_dataset->iterator->inputs;
    const struct data_entries *outputs = encoded_dataset->iterator->outputs;
    is_empty = (inputs != NULL && outputs != NULL && inputs->size + outputs->size == 0);
  }
  dataset_destroy(encoded_dataset);
  dataset_destroy(data);
  return unit_test_report("dataset_encode()", is_empty, "empty collections give empty collections");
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
 *   The number of failed checks.
 */
static int run_dataset_encode_unit_tests(void) {
  // Show friendly message.
  printf("------------------- dataset_encode(x, x, x, x) -------------------\n");
  // A NULL dataset or encoder, rows without a collection, and rows with empty ones.
  int failures = check_encode_refuses_null();
  failures += check_encode_refuses_incomplete_rows();
  failures += check_encode_of_empty_collections();
  // The raw dataset: one row with two inputs and one output.
  const int raw_inputs[] = {2, 3};
  struct dataset *raw_dataset = create_test_dataset(raw_inputs, 2, 5);
  if (raw_dataset == NULL) {
    printf("\n");
    return failures + unit_test_report("dataset_encode()", 0, "there is no dataset for the test");
  }
  // Encode the dataset with the test encoder.
  struct dataset *encoded_dataset = dataset_encode(raw_dataset, NULL, 0, &encode_entry_add_one);
  failures += check_encoded_dataset("dataset_encode()", encoded_dataset, check_encoded_dataset_row);
  dataset_destroy(raw_dataset);
  printf("\n");
  return failures;
}

/**
 * Check the row of the dataset dataset_int_encode() produced.
 *
 * Each string becomes one entry per character, holding the character's index
 * in the tokens: the inputs must hold 0, 1, 2 and 9, and the output must hold
 * 5.
 *
 * @param const struct data_row *encoded_row
 *   The encoded row to check.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_int_encoded_dataset_row(const struct data_row *encoded_row) {
  // 0, 1 and 2 come from "012", 9 from "9", and 5 from "5".
  const int expected_inputs[] = {0, 1, 2, 9};
  const int expected_outputs[] = {5};
  const int inputs_are_right = entries_hold_integers(encoded_row->inputs, expected_inputs, 4);
  int failures = unit_test_report("dataset_int_encode()", inputs_are_right, "the inputs are 0, 1, 2 and 9, the characters' indices");
  const int outputs_are_right = entries_hold_integers(encoded_row->outputs, expected_outputs, 1);
  failures += unit_test_report("dataset_int_encode()", outputs_are_right, "the output is 5, the character's index");
  return failures;
}

/**
 * Test dataset_int_encode().
 *
 * A NULL dataset must return NULL. The other case encodes a one-row dataset of
 * strings with the digits' token set: each string becomes one entry per
 * character, holding the character's index in the tokens.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_dataset_int_encode_unit_tests(void) {
  // Show friendly message.
  printf("------------------- dataset_int_encode(x, x, x) -------------------\n");
  // A NULL dataset: the encode must return NULL.
  struct dataset *without_dataset = dataset_int_encode(NULL, NULL, 0);
  int failures = unit_test_report("dataset_int_encode()", without_dataset == NULL, "no dataset gives NULL");
  // The token set the strings encode with.
  char tokens[] = "0123456789";
  int tokens_size = (int)strlen(tokens);
  // The string dataset: "012" and "9" as inputs, "5" as output.
  const char *string_inputs[] = {"012", "9"};
  struct dataset *string_dataset = create_test_string_dataset(string_inputs, 2, "5");
  if (string_dataset == NULL) {
    printf("\n");
    return failures + unit_test_report("dataset_int_encode()", 0, "there is no dataset for the test");
  }
  // Encode the strings with the token set.
  struct dataset *int_dataset = dataset_int_encode(string_dataset, tokens, tokens_size);
  failures += check_encoded_dataset("dataset_int_encode()", int_dataset, check_int_encoded_dataset_row);
  dataset_destroy(string_dataset);
  printf("\n");
  return failures;
}

/**
 * Tell whether a collection holds the texts expected of it. It prints each one
 * that is wrong.
 *
 * @param const struct data_entries *entries
 *   The collection, or NULL.
 * @param const char *const *expected_texts
 *   The texts.
 * @param const int count
 *   How many there are.
 *
 * @return int
 *   Returns 1 when the collection has this size and holds them, otherwise 0.
 */
static int entries_hold_texts(const struct data_entries *entries, const char *const *expected_texts, const int count) {
  if (entries == NULL || entries->size != count) {
    return 0;
  }
  int wrong_count = 0;
  for (int i = 0; i < count; i++) {
    const char *text = entries->entries[i]->data;
    if (text == NULL || strcmp(text, expected_texts[i]) != 0) {
      const char *shown_text = (text != NULL) ? text : "NULL";
      printf("  The entry %d holds %s instead of %s.\n", i, shown_text, expected_texts[i]);
      wrong_count++;
    }
  }
  return wrong_count == 0;
}

/**
 * Check the row of the dataset dataset_string_encode() produced.
 *
 * Each integer becomes one entry holding its decimal text: the inputs must
 * hold "42" and "7", and the output must hold "49".
 *
 * @param const struct data_row *encoded_row
 *   The encoded row to check.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_string_encoded_dataset_row(const struct data_row *encoded_row) {
  const char *expected_inputs[] = {"42", "7"};
  const char *expected_outputs[] = {"49"};
  const int inputs_are_right = entries_hold_texts(encoded_row->inputs, expected_inputs, 2);
  int failures = unit_test_report("dataset_string_encode()", inputs_are_right, "the inputs are the decimal texts 42 and 7");
  const int outputs_are_right = entries_hold_texts(encoded_row->outputs, expected_outputs, 1);
  failures += unit_test_report("dataset_string_encode()", outputs_are_right, "the output is the decimal text 49");
  return failures;
}

/**
 * Test dataset_string_encode().
 *
 * A NULL dataset must return NULL. The other case encodes a one-row dataset of
 * integers: each integer becomes one entry holding its decimal text.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_dataset_string_encode_unit_tests(void) {
  // Show friendly message.
  printf("------------------- dataset_string_encode(x) -------------------\n");
  // A NULL dataset: the encode must return NULL.
  struct dataset *without_dataset = dataset_string_encode(NULL);
  int failures = unit_test_report("dataset_string_encode()", without_dataset == NULL, "no dataset gives NULL");
  // The integer dataset: 42 and 7 as inputs, 49 as output.
  const int raw_inputs[] = {42, 7};
  struct dataset *int_dataset = create_test_dataset(raw_inputs, 2, 49);
  if (int_dataset == NULL) {
    printf("\n");
    return failures + unit_test_report("dataset_string_encode()", 0, "there is no dataset for the test");
  }
  // Encode the integers.
  struct dataset *string_dataset = dataset_string_encode(int_dataset);
  failures += check_encoded_dataset("dataset_string_encode()", string_dataset, check_string_encoded_dataset_row);
  dataset_destroy(int_dataset);
  printf("\n");
  return failures;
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
 *   The number of failed checks.
 */
static int check_one_hot_destroy_without_manual_cleanup(void) {
  // The integer dataset: 0 and 2 as inputs, 1 as output.
  const int raw_inputs[] = {0, 2};
  struct dataset *int_dataset = create_test_dataset(raw_inputs, 2, 1);
  // One-hot encode the indices over three tokens. A missing dataset gives NULL.
  struct dataset *one_hot_dataset = dataset_one_hot_encode(int_dataset, 3);
  const int is_encoded = (one_hot_dataset != NULL);
  // Destroy the encoded dataset with no manual cleanup at all: the entries'
  // destroy path must free every vector and its items.
  dataset_destroy(one_hot_dataset);
  // Destroy the raw dataset.
  dataset_destroy(int_dataset);
  return unit_test_report("dataset_destroy()", is_encoded, "a one-hot dataset needs no manual cleanup");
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
 * Tell whether a collection holds the vectors expected of it. It prints the place
 * of each one that is wrong.
 *
 * @param const struct data_entries *entries
 *   The collection, or NULL.
 * @param const int (*expected_vectors)[3]
 *   The vectors, of three values each.
 * @param const int count
 *   How many there are.
 *
 * @return int
 *   Returns 1 when the collection has this size and holds them, otherwise 0.
 */
static int entries_hold_vectors(const struct data_entries *entries, const int (*expected_vectors)[3], const int count) {
  if (entries == NULL || entries->size != count) {
    return 0;
  }
  int wrong_count = 0;
  for (int i = 0; i < count; i++) {
    struct vector *vector = entries->entries[i]->data;
    if (vector_holds_values(vector, expected_vectors[i]) == 0) {
      printf("  The entry %d holds another vector.\n", i);
      wrong_count++;
    }
  }
  return wrong_count == 0;
}

/**
 * Check the row of the dataset dataset_one_hot_encode() produced.
 *
 * The inputs hold the one-hot vectors of the indices 1 and 2 over three tokens,
 * and the output holds the one of the index 0.
 *
 * @param const struct data_row *encoded_row
 *   The encoded row to check.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_one_hot_encoded_dataset_row(const struct data_row *encoded_row) {
  const int expected_inputs[][3] = {{0, 1, 0}, {0, 0, 1}};
  const int expected_outputs[][3] = {{1, 0, 0}};
  const int inputs_are_right = entries_hold_vectors(encoded_row->inputs, expected_inputs, 2);
  int failures = unit_test_report("dataset_one_hot_encode()", inputs_are_right, "the inputs are the vectors [0, 1, 0] and [0, 0, 1]");
  const int outputs_are_right = entries_hold_vectors(encoded_row->outputs, expected_outputs, 1);
  failures += unit_test_report("dataset_one_hot_encode()", outputs_are_right, "the output is the vector [1, 0, 0]");
  return failures;
}

/**
 * Check that dataset_one_hot_encode() returns NULL for a value that has no place
 * among the tokens, and for a token count that leaves no place at all.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_one_hot_out_of_range_value(void) {
  const int values[] = {3, -1, 0, 0};
  const int token_counts[] = {3, 3, 0, -1};
  int failures = 0;
  for (int i = 0; i < 4; i++) {
    // The output fits whenever there is a token, so only the input can fail.
    struct dataset *int_dataset = create_test_dataset(&values[i], 1, 0);
    if (int_dataset == NULL) {
      return failures + unit_test_report("dataset_one_hot_encode()", 0, "there is no dataset for the test");
    }
    errno = 0;
    struct dataset *one_hot_dataset = dataset_one_hot_encode(int_dataset, token_counts[i]);
    const int reason = errno;
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "%d over %d tokens gives NULL and EINVAL (%d)", values[i], token_counts[i], reason);
    failures += unit_test_report("dataset_one_hot_encode()", one_hot_dataset == NULL && reason == EINVAL, name);
    dataset_destroy(one_hot_dataset);
    dataset_destroy(int_dataset);
  }
  return failures;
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
 *   The number of failed checks.
 */
static int run_dataset_one_hot_encode_unit_tests(void) {
  // Show friendly message.
  printf("------------------- dataset_one_hot_encode(x, x) -------------------\n");
  // A NULL dataset: the encode must return NULL.
  struct dataset *without_dataset = dataset_one_hot_encode(NULL, 3);
  int failures = unit_test_report("dataset_one_hot_encode()", without_dataset == NULL, "no dataset gives NULL");
  // The integer dataset: 1 and 2 as inputs, 0 as output.
  const int raw_inputs[] = {1, 2};
  struct dataset *int_dataset = create_test_dataset(raw_inputs, 2, 0);
  if (int_dataset == NULL) {
    printf("\n");
    return failures + unit_test_report("dataset_one_hot_encode()", 0, "there is no dataset for the test");
  }
  // One-hot encode the indices over three tokens.
  struct dataset *one_hot_dataset = dataset_one_hot_encode(int_dataset, 3);
  failures += check_encoded_dataset("dataset_one_hot_encode()", one_hot_dataset, check_one_hot_encoded_dataset_row);
  dataset_destroy(int_dataset);
  // A value outside the tokens: the encode must return NULL.
  failures += check_one_hot_out_of_range_value();
  // A one-hot dataset destroyed with no manual cleanup at all: Valgrind's
  // Memcheck and LeakSanitizer watch this path.
  failures += check_one_hot_destroy_without_manual_cleanup();
  printf("\n");
  return failures;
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
  const char digits[] = "0123456789";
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
 * Encode a dataset of integers with the encoder of these tests.
 *
 * @param const struct dataset *int_dataset
 *   The dataset to encode.
 *
 * @return struct dataset*
 *   What dataset_encode() returns.
 */
static struct dataset *encode_with_own_function(const struct dataset *int_dataset) {
  return dataset_encode(int_dataset, NULL, 0, encode_entry_add_one);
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
 * @param int expected_reason
 *   What errno has to hold after each refusal.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_encoder_refuses_missing_entries(const char *encoder_name, struct dataset *raw_dataset, struct dataset *(*encode)(const struct dataset *), int expected_reason) {
  const char *names[] = {"an entry without a value", "a slot without an entry"};
  if (raw_dataset == NULL) {
    return unit_test_report(encoder_name, 0, "there is no dataset for the test");
  }
  int failures = 0;
  struct data_entry **first_slot = &raw_dataset->iterator->inputs->entries[0];
  for (int i = 0; i < 2; i++) {
    if (i == 0) {
      allocator_free((*first_slot)->data);
      (*first_slot)->data = NULL;
    } else {
      data_entry_destroy(*first_slot);
      *first_slot = NULL;
    }
    errno = 0;
    struct dataset *encoded_dataset = encode(raw_dataset);
    const int reason = errno;
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "%s gives NULL and the reason %d (%d)", names[i], expected_reason, reason);
    failures += unit_test_report(encoder_name, encoded_dataset == NULL && reason == expected_reason, name);
    dataset_destroy(encoded_dataset);
  }
  dataset_destroy(raw_dataset);
  return failures;
}

/**
 * Check that dataset_int_encode() refuses a character that isn't in the tokens,
 * and every character when there are no tokens.
 *
 * @return int
 *   The number of failed checks.
 */
static int check_int_encode_unknown_characters(void) {
  // The third character stands behind the two that count, except in the last case.
  const char tokens[] = "01x";
  const char *names[] = {"a character outside the tokens", "a token count of 0", "missing tokens", "all characters among the tokens"};
  const char *token_sets[] = {tokens, tokens, NULL, tokens};
  const int token_counts[] = {2, 0, 2, 3};
  const int reasons[] = {EINVAL, EINVAL, EINVAL, 0};
  const char *strings[] = {"0x1"};
  struct dataset *string_dataset = create_test_string_dataset(strings, 1, "0");
  int failures = 0;
  for (int i = 0; i < 4; i++) {
    errno = 0;
    struct dataset *encoded_dataset = dataset_int_encode(string_dataset, token_sets[i], token_counts[i]);
    const int reason = errno;
    const int is_encoded = (encoded_dataset != NULL);
    const int must_be_encoded = (reasons[i] == 0);
    dataset_destroy(encoded_dataset);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "%s: encoded %d with the reason %d (%d and %d)", names[i], must_be_encoded, reasons[i], is_encoded, reason);
    failures += unit_test_report("dataset_int_encode()", is_encoded == must_be_encoded && reason == reasons[i], name);
  }
  dataset_destroy(string_dataset);
  return failures;
}

/**
 * Check what the encoders do with entries that they can't encode.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_encoder_refusals_unit_tests(void) {
  // Show friendly message.
  printf("------------------- encoders: entries that can't be encoded -------------------\n");
  const char *strings[] = {"012", "9"};
  const int numbers[] = {1, 2};
  struct dataset *string_dataset = create_test_string_dataset(strings, 2, "5");
  struct dataset *number_dataset = create_test_dataset(numbers, 2, 0);
  struct dataset *index_dataset = create_test_dataset(numbers, 2, 0);
  int failures = check_encoder_refuses_missing_entries("dataset_int_encode()", string_dataset, encode_with_digits, EINVAL);
  failures += check_encoder_refuses_missing_entries("dataset_string_encode()", number_dataset, dataset_string_encode, EINVAL);
  failures += check_encoder_refuses_missing_entries("dataset_one_hot_encode()", index_dataset, encode_over_three_tokens, EINVAL);
  // With a function of the caller, the reason is the one that it left.
  struct dataset *own_dataset = create_test_dataset(numbers, 2, 0);
  failures += check_encoder_refuses_missing_entries("dataset_encode()", own_dataset, encode_with_own_function, EDOM);
  failures += check_int_encode_unknown_characters();
  printf("\n");
  return failures;
}

/**
 * Run the unit tests of the data entry functions.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_data_entry_unit_tests(void) {
  int failures = run_data_entry_create_unit_tests();
  failures += run_data_entry_create_int_unit_tests();
  failures += run_data_entry_destroy_unit_tests();
  return failures;
}

/**
 * Run the unit tests of the data entries functions.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_data_entries_unit_tests(void) {
  int failures = run_data_entries_create_unit_tests();
  failures += run_data_entries_destroy_unit_tests();
  return failures;
}

/**
 * Run the unit tests of the data row functions.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_data_row_unit_tests(void) {
  int failures = run_data_row_create_unit_tests();
  failures += run_data_row_destroy_unit_tests();
  return failures;
}

/**
 * Run the unit tests of the dataset's own functions: create, destroy and
 * append_row.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_dataset_operations_unit_tests(void) {
  int failures = run_dataset_create_unit_tests();
  failures += run_dataset_destroy_unit_tests();
  failures += run_dataset_append_row_unit_tests();
  return failures;
}

/**
 * Run the unit tests of the encoding functions.
 *
 * @return int
 *   The number of failed checks.
 */
static int run_encoding_unit_tests(void) {
  int failures = run_dataset_encode_unit_tests();
  failures += run_dataset_int_encode_unit_tests();
  failures += run_dataset_string_encode_unit_tests();
  failures += run_dataset_one_hot_encode_unit_tests();
  failures += run_encoder_refusals_unit_tests();
  return failures;
}

/** {@inheritdoc} */
int run_dataset_unit_tests(void) {
  // Show friendly message.
  printf("=================== dataset unit tests ===================\n");
  int failures = run_data_entry_unit_tests();
  failures += run_data_entries_unit_tests();
  failures += run_data_row_unit_tests();
  failures += run_dataset_operations_unit_tests();
  failures += run_encoding_unit_tests();
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
