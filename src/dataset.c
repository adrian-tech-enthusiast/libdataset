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
 * @brief A dataset: the list of its rows, how a row comes in and goes out, and how all are
 *   printed.
 */

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <allocator.h>
#include "objects.h"

/** {@inheritdoc} */
struct dataset* dataset_create(void) {
  struct dataset *data = allocator_allocate(1, sizeof(*data));
  if (data == NULL) {
    return NULL;
  }
  *data = (struct dataset){.size = 0, .first = NULL, .last = NULL};
  return data;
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

/** {@inheritdoc} */
void dataset_internal_remove_row(struct data_row *row) {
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
struct data_row* dataset_first_row(const struct dataset *data) {
  if (data == NULL) {
    return NULL;
  }
  return data->first;
}

/** {@inheritdoc} */
struct data_row* dataset_last_row(const struct dataset *data) {
  if (data == NULL) {
    return NULL;
  }
  return data->last;
}

/**
 * Print one collection of a row between brackets.
 *
 * @param const struct data_entries *entries
 *   The collection.
 * @param data_entry_print_function print_entry
 *   The function that prints an entry.
 *
 * @return int
 *   0 when every entry was printed, otherwise 1.
 */
static int print_collection(const struct data_entries *entries, data_entry_print_function print_entry) {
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
 * @param int index
 *   Its place in the dataset, from 0. Its number in the line is larger by 1.
 * @param data_entry_print_function print_entry
 *   The function that prints an entry.
 *
 * @return int
 *   0 when every entry was printed, otherwise 1.
 */
static int print_row(const struct data_row *row, int index, data_entry_print_function print_entry) {
  printf("Row #%d: Input ", index + 1);
  int input_status = print_collection(row->inputs, print_entry);
  printf(" - Output ");
  int output_status = print_collection(row->outputs, print_entry);
  printf("\n");
  return input_status != 0 || output_status != 0;
}

/** {@inheritdoc} */
int dataset_print(const struct dataset *data, data_entry_print_function print_entry) {
  if (data == NULL || print_entry == NULL) {
    return 1;
  }
  int status = 0;
  int index = 0;
  printf("-----------------------------------------------\n");
  printf("Dataset: # rows %d.\n", data->size);
  for (const struct data_row *row = data->first; row != NULL; row = row->next) {
    if (print_row(row, index, print_entry) != 0) {
      status = 1;
    }
    index++;
  }
  printf("-----------------------------------------------\n");
  return status;
}
