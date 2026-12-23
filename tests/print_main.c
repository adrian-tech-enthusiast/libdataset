#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <matrixmath.h>
#include <strutils.h>
#include "../include/dataset.h"

/**
 * Create a test collection with integer entries.
 *
 * The collection holds one entry over each value of values. The print cases
 * print it and destroy it.
 *
 * @param const int *values
 *   The values of the collection; the collection copies them.
 * @param int count
 *   The number of values; at least 1.
 *
 * @return struct data_entries*
 *   The new collection, or NULL on failure. The caller destroys it with
 *   data_entries_destroy().
 */
static struct data_entries *create_int_entries(const int *values, int count) {
  // Create the collection.
  struct data_entries *entries = data_entries_create(count);
  if (entries == NULL) {
    return NULL;
  }
  // Create one entry over each value.
  for (int i = 0; i < count; i++) {
    entries->entries[i] = data_entry_create_int(values[i]);
    if (entries->entries[i] == NULL) {
      data_entries_destroy(entries);
      return NULL;
    }
  }
  // Return the new collection.
  return entries;
}

/**
 * Append a row with two inputs and one output to a dataset.
 *
 * @param struct dataset *data
 *   The dataset.
 * @param const int *input_values
 *   The two input values of the row; the row copies them.
 * @param int output_value
 *   The output value of the row.
 *
 * @return int
 *   0 on success, or 1 when the memory is missing.
 */
static int append_print_row(struct dataset *data, const int *input_values, int output_value) {
  struct data_row *row = data_row_create();
  if (row == NULL) {
    return 1;
  }
  row->inputs = create_int_entries(input_values, 2);
  row->outputs = create_int_entries(&output_value, 1);
  if (row->inputs == NULL || row->outputs == NULL || dataset_append_row(data, row) != 0) {
    data_row_destroy(row);
    return 1;
  }
  return 0;
}

/**
 * Create a test dataset with two rows of integer entries.
 *
 * The first row holds the inputs 1 and 2 and the output 3; the second row
 * holds the inputs 4 and 5 and the output 9.
 *
 * @return struct dataset*
 *   The new dataset with the two rows appended, or NULL on failure. The
 *   caller destroys it with dataset_destroy().
 */
static struct dataset *create_two_row_dataset(void) {
  // Create the dataset.
  struct dataset *data = dataset_create();
  if (data == NULL) {
    return NULL;
  }
  const int first_inputs[] = {1, 2};
  const int second_inputs[] = {4, 5};
  if (append_print_row(data, first_inputs, 3) != 0 || append_print_row(data, second_inputs, 9) != 0) {
    dataset_destroy(data);
    return NULL;
  }
  // Return the new dataset.
  return data;
}

/**
 * Print the status of a call that has to print nothing, or not everything.
 *
 * @param int status
 *   What the print function returned.
 */
static void print_status(int status) {
  printf(" status %d\n", status);
}

/**
 * Print a NULL entry, and an entry without a value, which have nothing to print.
 *
 * @param int (*print_entry)(const struct data_entry *)
 *   The function that prints an entry.
 *
 * @return int
 *   Returns EXIT_SUCCESS, or EXIT_FAILURE when the entry could not be created.
 */
static int print_missing_values(int (*print_entry)(const struct data_entry *)) {
  printf("NULL entry:");
  int status = print_entry(NULL);
  print_status(status);
  struct data_entry *empty_entry = data_entry_create(NULL);
  if (empty_entry == NULL) {
    fprintf(stderr, "The empty entry could not be created.\n");
    return EXIT_FAILURE;
  }
  printf("empty entry:");
  status = print_entry(empty_entry);
  print_status(status);
  // Destroy the entry; it holds no value to free.
  data_entry_destroy(empty_entry);
  return EXIT_SUCCESS;
}

/**
 * Print the output of data_entry_print_int() for its cases.
 *
 * The cases print the values 42, -7 and 0, then a NULL entry and an entry
 * with no value. The program writes each case to standard output; the build
 * compares the whole output with the expected file.
 *
 * @return int
 *   Returns EXIT_SUCCESS when every case ran, otherwise EXIT_FAILURE.
 */
static int print_int_entry_cases(void) {
  // Name the section for the reader of the output.
  printf("=== data_entry_print_int ===\n");
  // The values to print, one per case.
  const int case_values[] = {42, -7, 0};
  // The number of value cases.
  int num_cases = sizeof(case_values) / sizeof(case_values[0]);
  // Print one case per value.
  for (int i = 0; i < num_cases; i++) {
    // Create the entry over the value.
    struct data_entry *entry = data_entry_create_int(case_values[i]);
    if (entry == NULL) {
      fprintf(stderr, "data_entry_print_int: the entry could not be created.\n");
      return EXIT_FAILURE;
    }
    // Name the case, print the value and end the line.
    printf("input %d: ", case_values[i]);
    const int status = data_entry_print_int(entry);
    print_status(status);
    // Destroy the entry; it frees the value.
    data_entry_destroy(entry);
  }
  // Without a value, the function prints nothing.
  return print_missing_values(data_entry_print_int);
}

/**
 * Print the output of data_entry_print_string() for its cases.
 *
 * The cases print the strings "abc", "12 + 34" and the empty string, then a
 * NULL entry and an entry with no value. Each string is copied to the heap
 * with st_copy_string(), because the entry takes the copy over.
 *
 * @return int
 *   Returns EXIT_SUCCESS when every case ran, otherwise EXIT_FAILURE.
 */
static int print_string_entry_cases(void) {
  // Name the section for the reader of the output.
  printf("=== data_entry_print_string ===\n");
  // The strings to print, one per case.
  const char *case_values[] = {"abc", "12 + 34", ""};
  // The number of string cases.
  int num_cases = sizeof(case_values) / sizeof(case_values[0]);
  // Print one case per string.
  for (int i = 0; i < num_cases; i++) {
    // Copy the string to the heap: the entry takes it over and frees it on
    // destroy.
    char *string_copy = st_copy_string(case_values[i]);
    if (string_copy == NULL) {
      fprintf(stderr, "data_entry_print_string: the test string could not be copied.\n");
      return EXIT_FAILURE;
    }
    // Create the entry over the string.
    struct data_entry *entry = data_entry_create(string_copy);
    if (entry == NULL) {
      allocator_free(string_copy);
      fprintf(stderr, "data_entry_print_string: the entry could not be created.\n");
      return EXIT_FAILURE;
    }
    // Name the case, print the string and end the line.
    printf("string '%s': ", case_values[i]);
    const int status = data_entry_print_string(entry);
    print_status(status);
    // Destroy the entry; it frees the string.
    data_entry_destroy(entry);
  }
  // Without a value, the function prints nothing.
  return print_missing_values(data_entry_print_string);
}

/**
 * Destroy the vector of an entry, for the entry's destroy_value.
 *
 * @param void *value
 *   The vector.
 */
static void destroy_vector_value(void *value) {
  struct vector *vector_value = value;
  vector_destroy(vector_value);
}

/**
 * Print the output of data_entry_print_vector() for its cases.
 *
 * The case prints an entry that holds the vector 1, 2 and 3, then a NULL
 * entry and an entry with no value.
 *
 * @return int
 *   Returns EXIT_SUCCESS when every case ran, otherwise EXIT_FAILURE.
 */
static int print_vector_entry_cases(void) {
  // Name the section for the reader of the output.
  printf("=== data_entry_print_vector ===\n");
  // Create the vector the entry will hold.
  struct vector *vector_value = vector_create(3);
  if (vector_value == NULL) {
    fprintf(stderr, "data_entry_print_vector: the test vector could not be created.\n");
    return EXIT_FAILURE;
  }
  // Set the vector's values: 1, 2 and 3.
  for (int i = 0; i < 3; i++) {
    if (vector_set(vector_value, i, i + 1.0) == NULL) {
      vector_destroy(vector_value);
      fprintf(stderr, "data_entry_print_vector: the value %d could not be set.\n", i);
      return EXIT_FAILURE;
    }
  }
  // Create the entry over the vector: the entry takes it over.
  struct data_entry *entry = data_entry_create(vector_value);
  if (entry == NULL) {
    vector_destroy(vector_value);
    fprintf(stderr, "data_entry_print_vector: the entry could not be created.\n");
    return EXIT_FAILURE;
  }
  entry->destroy_value = destroy_vector_value;
  // Name the case, print the vector and end the line.
  printf("vector [1, 2, 3]: ");
  const int status = data_entry_print_vector(entry);
  print_status(status);
  // Destroy the entry; it destroys the vector with its items.
  data_entry_destroy(entry);
  // Without a value, the function prints nothing.
  return print_missing_values(data_entry_print_vector);
}

/**
 * Print one labelled collection of integer entries.
 *
 * The helper builds a collection over values, prints it with
 * data_entry_print_int(), and destroys it. The label names the case in the
 * output.
 *
 * @param const char *label
 *   The name of the case, written before the entries.
 * @param const int *values
 *   The values of the collection; the collection copies them.
 * @param int count
 *   The number of values; at least 1.
 *
 * @return int
 *   Returns EXIT_SUCCESS when the case ran, otherwise EXIT_FAILURE.
 */
static int print_int_collection_case(const char *label, const int *values, int count) {
  // Build the collection over the values.
  struct data_entries *entries = create_int_entries(values, count);
  if (entries == NULL) {
    fprintf(stderr, "data_entries_print: the test collection could not be created.\n");
    return EXIT_FAILURE;
  }
  // Name the case, print the collection and end the line.
  printf("%s: ", label);
  const int status = data_entries_print(entries, data_entry_print_int);
  print_status(status);
  // Destroy the collection; it frees the entries.
  data_entries_destroy(entries);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Print the collection case with a NULL slot in the middle, and then again with a
 * first entry that has lost its value.
 *
 * The collection holds the entries 1 and 3 with a NULL slot between them; the
 * print skips the NULL slot and writes "1, 3". Without the value of the first
 * entry it writes ", 3".
 *
 * @return int
 *   Returns EXIT_SUCCESS when the case ran, otherwise EXIT_FAILURE.
 */
static int print_null_slot_collection_case(void) {
  // Build a collection of three slots.
  struct data_entries *entries = data_entries_create(3);
  if (entries == NULL) {
    fprintf(stderr, "data_entries_print: the test collection could not be created.\n");
    return EXIT_FAILURE;
  }
  // Fill the first and last slots; the middle slot stays NULL.
  entries->entries[0] = data_entry_create_int(1);
  entries->entries[2] = data_entry_create_int(3);
  if (entries->entries[0] == NULL || entries->entries[2] == NULL) {
    data_entries_destroy(entries);
    fprintf(stderr, "data_entries_print: the test entries could not be created.\n");
    return EXIT_FAILURE;
  }
  // Name the case, print the collection and end the line.
  printf("NULL slot: ");
  int status = data_entries_print(entries, data_entry_print_int);
  print_status(status);
  // Take the value of the first entry away: its place stays empty.
  allocator_free(entries->entries[0]->data);
  entries->entries[0]->data = NULL;
  printf("entry without a value: ");
  status = data_entries_print(entries, data_entry_print_int);
  print_status(status);
  // Destroy the collection; it frees the entries and skips the NULL slot.
  data_entries_destroy(entries);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Print the collection case with NULL slots before the first entry.
 *
 * The collection holds two NULL slots, the entry 3, a NULL slot and the entry 5;
 * a comma stands only between two printed entries, so the print writes "3, 5".
 *
 * @return int
 *   Returns EXIT_SUCCESS when the case ran, otherwise EXIT_FAILURE.
 */
static int print_first_slot_null_collection_case(void) {
  struct data_entries *entries = data_entries_create(5);
  if (entries == NULL) {
    fprintf(stderr, "data_entries_print: the test collection could not be created.\n");
    return EXIT_FAILURE;
  }
  // Fill the third and the last slot; the others stay NULL.
  entries->entries[2] = data_entry_create_int(3);
  entries->entries[4] = data_entry_create_int(5);
  if (entries->entries[2] == NULL || entries->entries[4] == NULL) {
    data_entries_destroy(entries);
    fprintf(stderr, "data_entries_print: the test entries could not be created.\n");
    return EXIT_FAILURE;
  }
  // Name the case, print the collection and end the line.
  printf("NULL slots first: ");
  const int status = data_entries_print(entries, data_entry_print_int);
  print_status(status);
  data_entries_destroy(entries);
  return EXIT_SUCCESS;
}

/**
 * Print the output of data_entries_print() for its cases.
 *
 * The cases print a collection of three entries, one entry, a collection with
 * a NULL slot, one that begins with NULL slots, a NULL collection and a NULL
 * print function. The first four write the entries in order, separated by a
 * comma and a space; the last two write nothing.
 *
 * @return int
 *   Returns EXIT_SUCCESS when every case ran, otherwise EXIT_FAILURE.
 */
static int print_entries_cases(void) {
  // Name the section for the reader of the output.
  printf("=== data_entries_print ===\n");
  // The three-entry and one-entry cases.
  const int three_values[] = {1, 2, 3};
  if (print_int_collection_case("three entries", three_values, 3) == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  const int one_value[] = {7};
  if (print_int_collection_case("one entry", one_value, 1) == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // The NULL-slot case.
  if (print_null_slot_collection_case() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // The case with NULL slots before the first entry.
  if (print_first_slot_null_collection_case() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // The NULL-collection case: the function writes nothing.
  printf("NULL collection:");
  int status = data_entries_print(NULL, data_entry_print_int);
  print_status(status);
  // The NULL-print-function case: the function writes nothing.
  const int last_value[] = {1};
  struct data_entries *last_entries = create_int_entries(last_value, 1);
  if (last_entries == NULL) {
    fprintf(stderr, "data_entries_print: the test collection could not be created.\n");
    return EXIT_FAILURE;
  }
  printf("NULL print function:");
  status = data_entries_print(last_entries, NULL);
  print_status(status);
  // Destroy the collection; it frees the entry.
  data_entries_destroy(last_entries);
  // Return success status.
  return EXIT_SUCCESS;
}

/**
 * Print a dataset with a missing value, and then without one of its collections.
 *
 * @param struct dataset *data
 *   A dataset with two rows. The first row loses its first value and its outputs.
 */
static void print_incomplete_dataset(struct dataset *data) {
  struct data_entry *first_entry = data->iterator->inputs->entries[0];
  allocator_free(first_entry->data);
  first_entry->data = NULL;
  printf("an input without a value:\n");
  int status = dataset_print(data, data_entry_print_int);
  print_status(status);
  // The same for an output: the inputs of this row can be printed.
  struct data_entry *last_output = data->last->outputs->entries[0];
  data_entry_destroy(data->iterator->inputs->entries[0]);
  data->iterator->inputs->entries[0] = NULL;
  allocator_free(last_output->data);
  last_output->data = NULL;
  printf("an output without a value:\n");
  status = dataset_print(data, data_entry_print_int);
  print_status(status);
  // A row may have no collection at all.
  data_entries_destroy(data->last->outputs);
  data->last->outputs = NULL;
  printf("a row without outputs:\n");
  status = dataset_print(data, data_entry_print_int);
  print_status(status);
}

/**
 * Print the output of dataset_print() for its cases.
 *
 * The cases print a dataset with two rows, the same one when parts of it are
 * missing, an empty dataset, a dataset without a print function and a NULL dataset.
 * The last two write nothing.
 *
 * @return int
 *   Returns EXIT_SUCCESS when every case ran, otherwise EXIT_FAILURE.
 */
static int print_dataset_cases(void) {
  // Name the section for the reader of the output.
  printf("=== dataset_print ===\n");
  struct dataset *data = create_two_row_dataset();
  struct dataset *empty_data = dataset_create();
  if (data == NULL || empty_data == NULL) {
    fprintf(stderr, "dataset_print: the datasets could not be created.\n");
    dataset_destroy(data);
    dataset_destroy(empty_data);
    return EXIT_FAILURE;
  }
  // Name each case and print the dataset.
  printf("two rows:\n");
  int status = dataset_print(data, data_entry_print_int);
  print_status(status);
  printf("NULL print function:");
  status = dataset_print(data, NULL);
  print_status(status);
  print_incomplete_dataset(data);
  printf("empty:\n");
  status = dataset_print(empty_data, data_entry_print_int);
  print_status(status);
  printf("NULL:");
  status = dataset_print(NULL, data_entry_print_int);
  print_status(status);
  // Destroy the datasets; this frees the rows.
  dataset_destroy(data);
  dataset_destroy(empty_data);
  return EXIT_SUCCESS;
}

/**
 * Main function of the print program.
 *
 * The program runs the print-function cases and writes their output to
 * standard output. The build redirects that output to a file and compares it
 * with the expected file, so this program is the library's second test
 * program, next to the unit-test program.
 *
 * @return int
 *   Returns 0 on successful execution, or a non-zero value if an error occurs.
 */
int main(void) {
  // Print the entry, collection and dataset cases, in order.
  if (print_int_entry_cases() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (print_string_entry_cases() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (print_vector_entry_cases() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (print_entries_cases() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  if (print_dataset_cases() == EXIT_FAILURE) {
    return EXIT_FAILURE;
  }
  // Return success status.
  return EXIT_SUCCESS;
}
