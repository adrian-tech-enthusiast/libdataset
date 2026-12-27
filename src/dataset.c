/**
 * @file dataset.c
 * @brief The rows, and the dataset that owns them.
 */

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <allocator.h>
#include "../include/dataset.h"

/** {@inheritdoc} */
struct data_row *data_row_create(void) {
  struct data_row *row = allocator_allocate(1, sizeof(*row));
  if (row == NULL) {
    return NULL;
  }
  row->inputs = NULL;
  row->outputs = NULL;
  row->previous = NULL;
  row->next = NULL;
  return row;
}

/** {@inheritdoc} */
void data_row_destroy(struct data_row *row) {
  if (row == NULL) {
    return;
  }
  data_entries_destroy(row->inputs);
  data_entries_destroy(row->outputs);
  allocator_free(row);
}

/** {@inheritdoc} */
struct dataset *dataset_create(void) {
  struct dataset *data = allocator_allocate(1, sizeof(*data));
  if (data == NULL) {
    return NULL;
  }
  data->size = 0;
  data->iterator = NULL;
  data->last = NULL;
  return data;
}

/** {@inheritdoc} */
void dataset_destroy(struct dataset *data) {
  if (data == NULL) {
    return;
  }
  struct data_row *row = data->iterator;
  while (row != NULL) {
    struct data_row *next = row->next;
    data_row_destroy(row);
    row = next;
  }
  allocator_free(data);
}

/**
 * Print one collection of a row between brackets.
 *
 * @param const struct data_entries *entries
 *   The collection. A row may have none, and the brackets stay empty then.
 * @param int (*print_entry)(const struct data_entry *)
 *   The function that prints an entry.
 *
 * @return int
 *   0 when every entry was printed, otherwise 1.
 */
static int print_collection(const struct data_entries *entries, int (*print_entry)(const struct data_entry *)) {
  int status = 0;
  printf("[");
  if (entries != NULL) {
    status = data_entries_print(entries, print_entry);
  }
  printf("]");
  return status;
}

/**
 * Print a row on a line of its own.
 *
 * @param const struct data_row *row
 *   The row.
 * @param int row_number
 *   Its number; the first row has 1.
 * @param int (*print_entry)(const struct data_entry *)
 *   The function that prints an entry.
 *
 * @return int
 *   0 when every entry was printed, otherwise 1.
 */
static int print_row(const struct data_row *row, int row_number, int (*print_entry)(const struct data_entry *)) {
  printf("Row #%d: Input ", row_number);
  int input_status = print_collection(row->inputs, print_entry);
  printf(" - Output ");
  int output_status = print_collection(row->outputs, print_entry);
  printf("\n");
  return input_status != 0 || output_status != 0;
}

/** {@inheritdoc} */
int dataset_print(const struct dataset *data, int (*print_entry)(const struct data_entry *)) {
  if (data == NULL || print_entry == NULL) {
    return 1;
  }
  int status = 0;
  int row_number = 1;
  printf("-----------------------------------------------\n");
  printf("Dataset: # rows %d.\n", data->size);
  for (const struct data_row *row = data->iterator; row != NULL; row = row->next) {
    if (print_row(row, row_number, print_entry) != 0) {
      status = 1;
    }
    row_number++;
  }
  printf("-----------------------------------------------\n");
  return status;
}

/**
 * Tell whether a row is seen to be in a dataset. The only row of another dataset looks like a
 * free one.
 *
 * @param const struct dataset *data
 *   The dataset that the row would join.
 * @param const struct data_row *row
 *   The row.
 *
 * @return int
 *   1 when it is in a dataset, otherwise 0.
 */
static int is_row_taken(const struct dataset *data, const struct data_row *row) {
  // Among several rows, each one has a neighbour. The only row of this dataset is its last one.
  return row->previous != NULL || row->next != NULL || row == data->last;
}

/** {@inheritdoc} */
int dataset_append_row(struct dataset *data, struct data_row *row) {
  if (data == NULL || row == NULL) {
    return -1;
  }
  // A row that is appended twice would follow itself, or leave the rows behind it out.
  if (is_row_taken(data, row) || data->size == INT_MAX) {
    return -1;
  }
  if (data->last == NULL) {
    data->iterator = row;
  } else {
    data->last->next = row;
    row->previous = data->last;
  }
  data->last = row;
  data->size++;
  return 0;
}
