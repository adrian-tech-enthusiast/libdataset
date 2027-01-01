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

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <matrixmath.h>
#include <utf8.h>
#include "objects.h"

/**
 * How many bytes of a text go to the stream at once. In a program with threads, each call for the
 * stream waits for its lock, so a call for every byte would take about 20 times as long.
 */
#define PIECE_SIZE 1024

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

/**
 * Write a text between single quotes, with one space for each control character: a line break would
 * make two lines of a row, and an escape sequence would reach the terminal.
 *
 * @param const char *text
 *   The text.
 * @param FILE *stream
 *   The stream.
 *
 * @return bool
 *   true when the stream took all of it.
 */
static bool write_quoted_text(const char *text, FILE *stream) {
  char piece[PIECE_SIZE];
  piece[0] = '\'';
  size_t length = 1;
  const char *rest = text;
  while (*rest != '\0') {
    piece[length] = utf8_take_clean_byte(&rest);
    length++;
    if (length == PIECE_SIZE) {
      if (fprintf(stream, "%.*s", (int)length, piece) < 0) {
        return false;
      }
      length = 0;
    }
  }

  // A full piece was written above, so the closing quote has room.
  piece[length] = '\'';
  length++;
  return fprintf(stream, "%.*s", (int)length, piece) >= 0;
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
  bool is_written = false;
  if (entry->type == DATA_ENTRY_INT) {
    is_written = (fprintf(stream, "%d", entry->number) >= 0);
  } else if (entry->type == DATA_ENTRY_TEXT) {
    is_written = write_quoted_text(entry->address, stream);
  } else {
    is_written = (fprintf(stream, "<%zu bytes>", entry->size) >= 0);
  }
  return is_written ? DATASET_OK : DATASET_WRITE_FAILED;
}
