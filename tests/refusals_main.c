#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <allocator_counter.h>
#include "../include/dataset.h"

/**
 * Prints whether the library refused a call.
 *
 * The line goes to the standard error, where the messages of a library go too. On
 * the standard output it could be written over one of them, because each stream
 * has its own place in the file.
 *
 * @param const char *name
 *   What the call is.
 * @param int is_refused
 *   1 when it was refused, otherwise 0.
 */
static void print_refusal(const char *name, int is_refused) {
  fprintf(stderr, "%s: %s\n", name, (is_refused == 1) ? "refused" : "accepted");
}

/**
 * Prints whether the library refused to encode a dataset, and frees what it gave.
 *
 * @param const char *name
 *   What the call is.
 * @param struct dataset *encoded_dataset
 *   What the call gave.
 */
static void print_encoding(const char *name, struct dataset *encoded_dataset) {
  print_refusal(name, encoded_dataset == NULL);
  dataset_destroy(encoded_dataset);
}

/**
 * Creates a dataset of one row: the input 12, and the output 7.
 *
 * @return struct dataset*
 *   The dataset, or NULL when the memory is missing.
 */
static struct dataset *create_numbers(void) {
  struct dataset *data = dataset_create();
  struct data_row *row = data_row_create();
  if (dataset_append_row(data, row) != 0) {
    data_row_destroy(row);
    dataset_destroy(data);
    return NULL;
  }
  row->inputs = data_entries_create(1);
  row->outputs = data_entries_create(1);
  if (row->inputs == NULL || row->outputs == NULL) {
    dataset_destroy(data);
    return NULL;
  }
  row->inputs->entries[0] = data_entry_create_int(12);
  row->outputs->entries[0] = data_entry_create_int(7);
  return data;
}

/**
 * Creates, appends and prints with arguments that are refused.
 */
static void refuse_calls(void) {
  struct data_entries *entries = data_entries_create(-1);
  print_refusal("data_entries_create() with a negative size", entries == NULL);
  data_entries_destroy(entries);

  // Without the dataset, the lines that are missing below make the test fail.
  struct dataset *data = create_numbers();
  if (data == NULL) {
    return;
  }
  struct data_row *row = data_row_create();
  int status = dataset_append_row(NULL, row);
  print_refusal("dataset_append_row() without a dataset", status != 0);
  data_row_destroy(row);
  status = dataset_append_row(data, NULL);
  print_refusal("dataset_append_row() without a row", status != 0);
  status = dataset_append_row(data, data->last);
  print_refusal("dataset_append_row() of a row that is there already", status != 0);
  data->size = INT_MAX;
  row = data_row_create();
  status = dataset_append_row(data, row);
  print_refusal("dataset_append_row() to a full dataset", status != 0);
  data_row_destroy(row);

  status = data_entry_print_int(NULL);
  print_refusal("data_entry_print_int() without an entry", status);
  status = data_entry_print_string(NULL);
  print_refusal("data_entry_print_string() without an entry", status);
  status = data_entry_print_vector(NULL);
  print_refusal("data_entry_print_vector() without an entry", status);
  status = data_entries_print(NULL, data_entry_print_int);
  print_refusal("data_entries_print() without a collection", status);
  status = dataset_print(NULL, data_entry_print_int);
  print_refusal("dataset_print() without a dataset", status);
  status = dataset_print(data, NULL);
  print_refusal("dataset_print() without a function", status);
  dataset_destroy(data);
}

/**
 * Encodes datasets that can't be encoded.
 */
static void refuse_encodings(void) {
  // Without the datasets, the lines that are missing below make the test fail.
  struct dataset *numbers = create_numbers();
  struct dataset *texts = dataset_string_encode(numbers);
  if (numbers == NULL || texts == NULL) {
    dataset_destroy(numbers);
    return;
  }
  struct dataset *encoded_dataset = dataset_string_encode(NULL);
  print_encoding("dataset_string_encode() without a dataset", encoded_dataset);
  encoded_dataset = dataset_int_encode(texts, "0123456", 7);
  print_encoding("dataset_int_encode() of a character outside the tokens", encoded_dataset);
  encoded_dataset = dataset_int_encode(texts, NULL, 7);
  print_encoding("dataset_int_encode() without tokens", encoded_dataset);
  encoded_dataset = dataset_one_hot_encode(numbers, 12);
  print_encoding("dataset_one_hot_encode() of a number that is too large", encoded_dataset);
  encoded_dataset = dataset_one_hot_encode(numbers, 0);
  print_encoding("dataset_one_hot_encode() without tokens", encoded_dataset);
  // Take the entries away, and then the collection.
  data_entry_destroy(numbers->iterator->inputs->entries[0]);
  numbers->iterator->inputs->entries[0] = NULL;
  encoded_dataset = dataset_string_encode(numbers);
  print_encoding("dataset_string_encode() without an entry", encoded_dataset);
  data_entry_destroy(texts->iterator->inputs->entries[0]);
  texts->iterator->inputs->entries[0] = NULL;
  encoded_dataset = dataset_int_encode(texts, "0123456789", 10);
  print_encoding("dataset_int_encode() without an entry", encoded_dataset);
  data_entries_destroy(numbers->iterator->inputs);
  numbers->iterator->inputs = NULL;
  encoded_dataset = dataset_string_encode(numbers);
  print_encoding("dataset_string_encode() of a row without inputs", encoded_dataset);
  dataset_destroy(texts);
  dataset_destroy(numbers);
}

/**
 * Creates a dataset and makes all three encodings, as far as there is memory.
 *
 * @return int
 *   0 when everything was made, otherwise 1.
 */
static int encode_everything(void) {
  struct dataset *numbers = create_numbers();
  struct dataset *texts = dataset_string_encode(numbers);
  struct dataset *digits = dataset_int_encode(texts, "0123456789", 10);
  struct dataset *vectors = dataset_one_hot_encode(digits, 10);
  const int status = (vectors == NULL) ? 1 : 0;
  dataset_destroy(vectors);
  dataset_destroy(digits);
  dataset_destroy(texts);
  dataset_destroy(numbers);
  return status;
}

/**
 * Makes everything again and again, and lets each allocation fail once.
 *
 * @param struct allocator_counter *counter
 *   The counter behind the allocator.
 */
static void refuse_without_memory(struct allocator_counter *counter) {
  size_t refused_count = 0;
  int status = 1;
  while (status != 0) {
    allocator_counter_fail_once(counter, refused_count + 1);
    status = encode_everything();
    allocator_counter_fail_none(counter);
    refused_count += (size_t)status;
  }
  fprintf(stderr, "Encoding was refused at each of %zu allocations.\n", refused_count);
}

/**
 * Makes calls that the library must refuse, and prints whether they were refused.
 *
 * The standard error goes where the standard output goes, and what comes there is
 * compared with tests/expected/refusals.txt. So a message of the library is seen,
 * wherever it was printed.
 *
 * @return int
 *   EXIT_SUCCESS, or EXIT_FAILURE when the test can't start.
 */
int main(void) {
  static struct allocator_counter counter;
  const FILE *errors = freopen("/dev/stdout", "a", stderr);
  if (errors == NULL || allocator_counter_start(&counter, NULL) != 0) {
    return EXIT_FAILURE;
  }
  const struct allocator counting_allocator = allocator_counter_functions(&counter);
  if (allocator_set(&counting_allocator) != 0) {
    return EXIT_FAILURE;
  }
  refuse_calls();
  refuse_encodings();
  refuse_without_memory(&counter);
  return EXIT_SUCCESS;
}
