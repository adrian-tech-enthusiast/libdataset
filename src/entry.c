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
 * @file entry.c
 * @brief One value: to read it, and to write it as text.
 */

#include <stddef.h>
#include <stdio.h>
#include <matrixmath.h>
#include "objects.h"

/** {@inheritdoc} */
const int* data_entry_int(const struct data_entry *entry) {
  if (entry == NULL || entry->type != DATA_ENTRY_INT) {
    return NULL;
  }
  return &entry->number;
}

/** {@inheritdoc} */
const char* data_entry_text(const struct data_entry *entry) {
  if (entry == NULL || entry->type != DATA_ENTRY_TEXT) {
    return NULL;
  }
  return entry->address;
}

/** {@inheritdoc} */
const struct vector* data_entry_vector(const struct data_entry *entry) {
  if (entry == NULL || entry->type != DATA_ENTRY_VECTOR) {
    return NULL;
  }
  return &entry->vector;
}

/** {@inheritdoc} */
const void* data_entry_bytes(const struct data_entry *entry, size_t size) {
  if (entry == NULL || entry->type != DATA_ENTRY_BYTES || entry->size != size) {
    return NULL;
  }
  return entry->address;
}

/** {@inheritdoc} */
enum dataset_status data_entry_write_text(const struct data_entry *entry, FILE *stream) {
  if (entry == NULL || stream == NULL) {
    return DATASET_BAD_ARGUMENT;
  }
  if (entry->type == DATA_ENTRY_VECTOR) {
    enum matrix_status vector_status = vector_write_text(&entry->vector, stream);
    return (vector_status == MATRIX_OK) ? DATASET_OK : DATASET_WRITE_FAILED;
  }
  int length = 0;
  if (entry->type == DATA_ENTRY_INT) {
    length = fprintf(stream, "%d", entry->number);
  } else if (entry->type == DATA_ENTRY_TEXT) {
    const char *text = entry->address;
    length = fprintf(stream, "'%s'", text);
  } else {
    length = fprintf(stream, "<%zu bytes>", entry->size);
  }
  return (length < 0) ? DATASET_WRITE_FAILED : DATASET_OK;
}
