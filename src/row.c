/**
 * @file row.c
 * @brief A row: its inputs, its outputs, and the way to the rows beside it. A program creates it
 *   for its dataset, and encode.c for a new one.
 */

#include <stddef.h>
#include <allocator.h>
#include "objects.h"

/** {@inheritdoc} */
struct data_row *data_row_internal_create_with(struct data_entries *inputs, struct data_entries *outputs) {
  struct data_row *row = NULL;
  if (inputs != NULL && outputs != NULL) {
    row = allocator_allocate(1, sizeof(*row));
  }
  if (row == NULL) {
    data_entries_internal_free(inputs);
    data_entries_internal_free(outputs);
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
  return data_row_internal_create_with(inputs, outputs);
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
void data_row_destroy(struct data_row *row) {
  if (row == NULL) {
    return;
  }
  if (row->dataset != NULL) {
    dataset_internal_remove_row(row);
  }
  data_entries_internal_free(row->inputs);
  data_entries_internal_free(row->outputs);
  allocator_free(row);
}
