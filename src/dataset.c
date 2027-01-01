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
 * @file dataset.c
 * @brief A dataset: the list of its rows.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include "objects.h"

/**
 * The line before and behind the rows of a dataset.
 */
#define FRAME_LINE "-----------------------------------------------\n"

/** {@inheritdoc} */
struct dataset* dataset_create(void) {
  struct dataset *data = allocator_allocate(1, sizeof(*data));
  if (data == NULL) {
    return NULL;
  }
  allocator_list_start(&data->rows, sizeof(struct data_row *));
  data->row_count = 0;
  data->class_count = 0;
  data_internal_start_row(&data->draft);
  return data;
}

/** {@inheritdoc} */
void dataset_destroy(struct dataset **data) {
  if (data == NULL || *data == NULL) {
    return;
  }
  struct data_row **rows = (*data)->rows.items;
  for (size_t i = 0; i < (*data)->row_count; i++) {
    allocator_free(rows[i]);
  }
  allocator_list_free(&(*data)->rows);
  data_internal_free_row_lists(&(*data)->draft.row);
  allocator_free(*data);
  *data = NULL;
}

/**
 * Pack a row, and add it to the end of a dataset.
 *
 * @param struct dataset *data
 *   The dataset.
 * @param const struct data_row *row
 *   The row, which is built. It stays as it is.
 *
 * @return enum dataset_status
 *   DATASET_OK, what the row remembers of an entry that it could not take, or DATASET_NO_MEMORY.
 *   After a refusal the dataset is as it was.
 */
static enum dataset_status add_packed(struct dataset *data, const struct data_row *row) {
  if (data->row_count == data->rows.count && allocator_list_add(&data->rows) == NULL) {
    return DATASET_NO_MEMORY;
  }
  struct data_row **rows = data->rows.items;
  enum dataset_status status = data_internal_pack_row(row, &rows[data->row_count]);
  if (status == DATASET_OK) {
    data->row_count++;
  }
  return status;
}

/** {@inheritdoc} */
enum dataset_status dataset_internal_add_draft(struct dataset *data) {
  enum dataset_status status = add_packed(data, &data->draft.row);
  data_internal_clear_row(&data->draft);
  return status;
}

/**
 * Tell whether an array is there when it has to be.
 *
 * @param const void *values
 *   The array, or NULL.
 * @param size_t count
 *   How many values it has to have.
 *
 * @return bool
 *   true for an array, and for NULL with 0 values.
 */
static bool has_array(const void *values, size_t count) {
  return values != NULL || count == 0;
}

/**
 * Add integers to a collection.
 *
 * @param struct data_entries *entries
 *   The collection.
 * @param const int *values
 *   The integers.
 * @param size_t count
 *   How many there are.
 */
static void add_ints(struct data_entries *entries, const int *values, size_t count) {
  for (size_t i = 0; i < count; i++) {
    data_entries_add_int(entries, values[i]);
  }
}

/** {@inheritdoc} */
enum dataset_status dataset_add_ints(struct dataset *data, const int *inputs, size_t input_count, const int *outputs, size_t output_count) {
  if (data == NULL || !has_array(inputs, input_count) || !has_array(outputs, output_count)) {
    return DATASET_BAD_ARGUMENT;
  }
  add_ints(&data->draft.row.inputs, inputs, input_count);
  add_ints(&data->draft.row.outputs, outputs, output_count);
  return dataset_internal_add_draft(data);
}

/**
 * Add texts to a collection.
 *
 * @param struct data_entries *entries
 *   The collection.
 * @param const char *const *texts
 *   The texts.
 * @param size_t count
 *   How many there are.
 */
static void add_texts(struct data_entries *entries, const char *const *texts, size_t count) {
  for (size_t i = 0; i < count; i++) {
    data_entries_add_text(entries, texts[i]);
  }
}

/** {@inheritdoc} */
enum dataset_status dataset_add_texts(struct dataset *data, const char *const *inputs, size_t input_count, const char *const *outputs, size_t output_count) {
  if (data == NULL || !has_array(inputs, input_count) || !has_array(outputs, output_count)) {
    return DATASET_BAD_ARGUMENT;
  }
  add_texts(&data->draft.row.inputs, inputs, input_count);
  add_texts(&data->draft.row.outputs, outputs, output_count);
  return dataset_internal_add_draft(data);
}

/** {@inheritdoc} */
enum dataset_status dataset_add_row(struct dataset *data, struct data_row **row) {
  if (row == NULL) {
    return DATASET_BAD_ARGUMENT;
  }
  enum dataset_status status = DATASET_OK;
  if (data == NULL) {
    status = DATASET_BAD_ARGUMENT;
  } else if (*row == NULL) {
    status = DATASET_NO_MEMORY;
  } else {
    status = add_packed(data, *row);
  }
  data_row_destroy(row);
  return status;
}

/** {@inheritdoc} */
enum dataset_status dataset_remove_row(struct dataset *data, size_t index) {
  if (data == NULL || index >= data->row_count) {
    return DATASET_BAD_ARGUMENT;
  }
  struct data_row **rows = data->rows.items;
  allocator_free(rows[index]);
  data->row_count--;
  memmove(&rows[index], &rows[index + 1], (data->row_count - index) * sizeof(rows[0]));
  return DATASET_OK;
}

/** {@inheritdoc} */
size_t dataset_count_rows(const struct dataset *data) {
  return (data == NULL) ? 0 : data->row_count;
}

/** {@inheritdoc} */
const struct data_row* dataset_row_at(const struct dataset *data, size_t index) {
  if (data == NULL || index >= data->row_count) {
    return NULL;
  }
  struct data_row *const *rows = data->rows.items;
  return rows[index];
}

/**
 * Write a row on a line of its own.
 *
 * @param const struct data_row *row
 *   The row.
 * @param size_t number
 *   Its number in the line, from 1.
 * @param FILE *stream
 *   The stream.
 *
 * @return enum dataset_status
 *   DATASET_OK, or DATASET_WRITE_FAILED.
 */
static enum dataset_status write_row(const struct data_row *row, size_t number, FILE *stream) {
  if (fprintf(stream, "Row #%zu: Input [", number) < 0) {
    return DATASET_WRITE_FAILED;
  }
  enum dataset_status status = data_entries_write_text(&row->inputs, stream);
  if (status == DATASET_OK && fprintf(stream, "] - Output [") < 0) {
    status = DATASET_WRITE_FAILED;
  }
  if (status == DATASET_OK) {
    status = data_entries_write_text(&row->outputs, stream);
  }
  if (status == DATASET_OK && fprintf(stream, "]\n") < 0) {
    status = DATASET_WRITE_FAILED;
  }
  return status;
}

/** {@inheritdoc} */
enum dataset_status dataset_write_text(const struct dataset *data, FILE *stream) {
  if (data == NULL || stream == NULL) {
    return DATASET_BAD_ARGUMENT;
  }
  if (fprintf(stream, FRAME_LINE "Dataset: # rows %zu.\n", data->row_count) < 0) {
    return DATASET_WRITE_FAILED;
  }
  struct data_row *const *rows = data->rows.items;
  enum dataset_status status = DATASET_OK;
  for (size_t i = 0; i < data->row_count && status == DATASET_OK; i++) {
    status = write_row(rows[i], i + 1, stream);
  }
  if (status == DATASET_OK && fprintf(stream, FRAME_LINE) < 0) {
    status = DATASET_WRITE_FAILED;
  }
  return status;
}
