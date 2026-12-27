/**
 * @file dataset.c
 * @brief The rows, and the dataset that has them.
 */

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <allocator.h>
#include "objects.h"

/** {@inheritdoc} */
struct data_row *data_row_create_with(struct data_entries *inputs, struct data_entries *outputs) {
  struct data_row *row = NULL;
  if (inputs != NULL && outputs != NULL) {
    row = allocator_allocate(1, sizeof(*row));
  }
  if (row == NULL) {
    data_entries_free(inputs);
    data_entries_free(outputs);
    return NULL;
  }
  inputs->is_owned = 1;
  outputs->is_owned = 1;
  *row = (struct data_row){.inputs = inputs, .outputs = outputs, .dataset = NULL, .previous = NULL, .next = NULL};
  return row;
}

/** {@inheritdoc} */
struct data_row *data_row_create(int input_count, int output_count) {
  struct data_entries *inputs = data_entries_create(input_count);
  struct data_entries *outputs = data_entries_create(output_count);
  return data_row_create_with(inputs, outputs);
}

/**
 * Take a row out of its dataset, and join the rows beside it.
 *
 * @param struct data_row *row
 *   The row, which a dataset has. Its own fields still name its neighbours afterwards.
 */
static void leave_dataset(struct data_row *row) {
  struct dataset *data = row->dataset;
  if (row->previous == NULL) {
    data->first = row->next;
  } else {
    row->previous->next = row->next;
  }
  if (row->next == NULL) {
    data->last = row->previous;
  } else {
    row->next->previous = row->previous;
  }
  data->size--;
}

/** {@inheritdoc} */
void data_row_destroy(struct data_row *row) {
  if (row == NULL) {
    return;
  }
  if (row->dataset != NULL) {
    leave_dataset(row);
  }
  data_entries_free(row->inputs);
  data_entries_free(row->outputs);
  allocator_free(row);
}

/** {@inheritdoc} */
struct data_entries *data_row_inputs(const struct data_row *row) {
  if (row == NULL) {
    return NULL;
  }
  return row->inputs;
}

/** {@inheritdoc} */
struct data_entries *data_row_outputs(const struct data_row *row) {
  if (row == NULL) {
    return NULL;
  }
  return row->outputs;
}

/** {@inheritdoc} */
struct data_row *data_row_next(const struct data_row *row) {
  if (row == NULL) {
    return NULL;
  }
  return row->next;
}

/** {@inheritdoc} */
struct data_row *data_row_previous(const struct data_row *row) {
  if (row == NULL) {
    return NULL;
  }
  return row->previous;
}

/** {@inheritdoc} */
struct dataset *dataset_create(void) {
  struct dataset *data = allocator_allocate(1, sizeof(*data));
  if (data == NULL) {
    return NULL;
  }
  *data = (struct dataset){.size = 0, .first = NULL, .last = NULL};
  return data;
}

/** {@inheritdoc} */
void dataset_destroy(struct dataset *data) {
  if (data == NULL) {
    return;
  }
  // Each row leaves the dataset, so the next one becomes the first.
  while (data->first != NULL) {
    data_row_destroy(data->first);
  }
  allocator_free(data);
}

/** {@inheritdoc} */
int dataset_size(const struct dataset *data) {
  if (data == NULL) {
    return 0;
  }
  return data->size;
}

/** {@inheritdoc} */
struct data_row *dataset_first_row(const struct dataset *data) {
  if (data == NULL) {
    return NULL;
  }
  return data->first;
}

/** {@inheritdoc} */
struct data_row *dataset_last_row(const struct dataset *data) {
  if (data == NULL) {
    return NULL;
  }
  return data->last;
}

/** {@inheritdoc} */
int dataset_add_row(struct dataset *data, struct data_row *row) {
  if (row == NULL || row->dataset != NULL) {
    return 1;
  }
  if (data == NULL || data->size == INT_MAX) {
    data_row_destroy(row);
    return 1;
  }
  if (data->last == NULL) {
    data->first = row;
  } else {
    data->last->next = row;
  }
  row->previous = data->last;
  row->dataset = data;
  data->last = row;
  data->size++;
  return 0;
}

/**
 * Print one collection of a row between brackets.
 *
 * @param const struct data_entries *entries
 *   The collection.
 * @param int (*print_entry)(const struct data_entry *entry)
 *   The function that prints an entry.
 *
 * @return int
 *   0 when every entry was printed, otherwise 1.
 */
static int print_collection(const struct data_entries *entries, int (*print_entry)(const struct data_entry *entry)) {
  printf("[");
  int status = data_entries_print(entries, print_entry);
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
 * @param int (*print_entry)(const struct data_entry *entry)
 *   The function that prints an entry.
 *
 * @return int
 *   0 when every entry was printed, otherwise 1.
 */
static int print_row(const struct data_row *row, int row_number, int (*print_entry)(const struct data_entry *entry)) {
  printf("Row #%d: Input ", row_number);
  int input_status = print_collection(row->inputs, print_entry);
  printf(" - Output ");
  int output_status = print_collection(row->outputs, print_entry);
  printf("\n");
  return input_status != 0 || output_status != 0;
}

/** {@inheritdoc} */
int dataset_print(const struct dataset *data, int (*print_entry)(const struct data_entry *entry)) {
  if (data == NULL || print_entry == NULL) {
    return 1;
  }
  int status = 0;
  int row_number = 1;
  printf("-----------------------------------------------\n");
  printf("Dataset: # rows %d.\n", data->size);
  for (const struct data_row *row = data->first; row != NULL; row = row->next) {
    if (print_row(row, row_number, print_entry) != 0) {
      status = 1;
    }
    row_number++;
  }
  printf("-----------------------------------------------\n");
  return status;
}
