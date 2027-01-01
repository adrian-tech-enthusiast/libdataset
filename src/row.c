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
 * @brief A row: its two collections, and the way from one that is built to one that is packed.
 */

#include <stddef.h>
#include <allocator.h>
#include <num_size.h>
#include "objects.h"

/** {@inheritdoc} */
void data_internal_start_row(struct built_row *built) {
  built->status = DATASET_OK;
  data_internal_start_entries(&built->row.inputs, &built->input_lists, &built->status);
  data_internal_start_entries(&built->row.outputs, &built->output_lists, &built->status);
}

/** {@inheritdoc} */
void data_internal_clear_row(struct built_row *built) {
  built->status = DATASET_OK;
  data_internal_clear_entries(&built->row.inputs);
  data_internal_clear_entries(&built->row.outputs);
}

/** {@inheritdoc} */
void data_internal_free_row_lists(struct data_row *row) {
  data_internal_free_entries(&row->inputs);
  data_internal_free_entries(&row->outputs);
}

/** {@inheritdoc} */
struct data_row* data_row_create(void) {
  struct built_row *built = allocator_allocate(1, sizeof(*built));
  if (built == NULL) {
    return NULL;
  }
  data_internal_start_row(built);
  return &built->row;
}

/** {@inheritdoc} */
void data_row_destroy(struct data_row **row) {
  if (row == NULL || *row == NULL) {
    return;
  }
  data_internal_free_row_lists(*row);
  allocator_free(*row);
  *row = NULL;
}

/** {@inheritdoc} */
struct data_entries* data_row_get_inputs(struct data_row *row) {
  return (row == NULL) ? NULL : &row->inputs;
}

/** {@inheritdoc} */
struct data_entries* data_row_get_outputs(struct data_row *row) {
  return (row == NULL) ? NULL : &row->outputs;
}

/** {@inheritdoc} */
const struct data_entries* data_row_view_inputs(const struct data_row *row) {
  return (row == NULL) ? NULL : &row->inputs;
}

/** {@inheritdoc} */
const struct data_entries* data_row_view_outputs(const struct data_row *row) {
  return (row == NULL) ? NULL : &row->outputs;
}

/** {@inheritdoc} */
const struct data_entry* data_row_input_at(const struct data_row *row, size_t index) {
  const struct data_entries *inputs = data_row_view_inputs(row);
  return data_entries_at(inputs, index);
}

/** {@inheritdoc} */
const struct data_entry* data_row_output_at(const struct data_row *row, size_t index) {
  const struct data_entries *outputs = data_row_view_outputs(row);
  return data_entries_at(outputs, index);
}

/**
 * Tell how many bytes a packed row needs without its entries, rounded up so that what stands behind
 * them begins at an address that is right for every type.
 *
 * @return size_t
 *   The number of bytes.
 */
static size_t measure_bare_row(void) {
  size_t alignment = _Alignof(max_align_t);
  return num_divide_up(sizeof(struct data_row), alignment) * alignment;
}

/**
 * Tell how many bytes a row needs when it is packed.
 *
 * @param const struct data_row *row
 *   The row, which is built.
 *
 * @return size_t
 *   The number of bytes, or SIZE_MAX when it is too large for a size_t.
 */
static size_t measure_row(const struct data_row *row) {
  size_t bare_size = measure_bare_row();
  size_t input_size = data_internal_measure_entries(&row->inputs);
  size_t output_size = data_internal_measure_entries(&row->outputs);
  size_t size = allocator_size_add(bare_size, input_size);
  return allocator_size_add(size, output_size);
}

/** {@inheritdoc} */
enum dataset_status data_internal_pack_row(const struct data_row *row, struct data_row **packed_out) {
  *packed_out = NULL;
  enum dataset_status status = *row->inputs.lists->status;
  if (status != DATASET_OK) {
    return status;
  }
  size_t size = measure_row(row);
  void *block = allocator_allocate(1, size);
  if (block == NULL) {
    return DATASET_NO_MEMORY;
  }
  struct data_row *packed = block;
  unsigned char *place = block;
  place += measure_bare_row();
  packed->inputs = data_internal_pack_entries(&row->inputs, place);
  place += data_internal_measure_entries(&row->inputs);
  packed->outputs = data_internal_pack_entries(&row->outputs, place);
  *packed_out = packed;
  return DATASET_OK;
}
