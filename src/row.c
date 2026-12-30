/*
  +----------------------------------------------------------------------+
  | Copyright 2024-2026 Adrián Morelos                                   |
  +----------------------------------------------------------------------+
  | This source file is subject to the Apache License 2.0 that is        |
  | bundled with this package in the file LICENSE, and is available      |
  | through the World Wide Web at                                        |
  | <https://www.apache.org/licenses/LICENSE-2.0>.                       |
  |                                                                      |
  | SPDX-License-Identifier: Apache-2.0                                  |
  +----------------------------------------------------------------------+
  | Author: Adrián Morelos <https://github.com/adrian-tech-enthusiast>   |
  +----------------------------------------------------------------------+
*/

/**
 * @file row.c
 * @brief A row: its inputs, its outputs, and the way to the rows beside it. A program creates it
 *   for its dataset, and encode.c for a new one.
 */

#include <stddef.h>
#include <allocator.h>
#include "objects.h"

/** {@inheritdoc} */
struct data_row* data_row_create(int input_count, int output_count) {
  // As a size_t, a negative number would be huge, and only luck would let the allocation fail.
  if (input_count < 0 || output_count < 0) {
    return NULL;
  }
  struct data_row *row = allocator_allocate(1, sizeof(*row));
  if (row == NULL) {
    return NULL;
  }
  *row = (struct data_row){.inputs = NULL, .outputs = NULL, .dataset = NULL, .previous = NULL, .next = NULL};
  row->inputs = data_internal_entries_create(input_count);
  row->outputs = data_internal_entries_create(output_count);
  if (row->inputs == NULL || row->outputs == NULL) {
    data_row_destroy(row);
    return NULL;
  }
  return row;
}

/** {@inheritdoc} */
struct data_entries* data_row_inputs(const struct data_row *row) {
  if (row == NULL) {
    return NULL;
  }
  return row->inputs;
}

/** {@inheritdoc} */
struct data_entries* data_row_outputs(const struct data_row *row) {
  if (row == NULL) {
    return NULL;
  }
  return row->outputs;
}

/** {@inheritdoc} */
struct data_row* data_row_next(const struct data_row *row) {
  if (row == NULL) {
    return NULL;
  }
  return row->next;
}

/** {@inheritdoc} */
struct data_row* data_row_previous(const struct data_row *row) {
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
  data_internal_entries_destroy(row->inputs);
  data_internal_entries_destroy(row->outputs);
  allocator_free(row);
}
