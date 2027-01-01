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
#include <utf8.h>
#include "objects.h"

/**
 * The most bytes of a text that are written at once. The precision of fprintf() is an int, so a
 * text of any length needs a limit.
 */
#define LONGEST_PIECE 4096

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
 * Count the bytes at the start of a text before its first control character.
 *
 * @param const char *text
 *   The text.
 *
 * @return size_t
 *   The number of bytes, at most LONGEST_PIECE.
 */
static size_t measure_piece(const char *text) {
  size_t length = 0;
  while (length < LONGEST_PIECE && text[length] != '\0' && utf8_measure_control(&text[length]) == 0) {
    length++;
  }
  return length;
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
 * @return int
 *   What the last fprintf() gave: a negative number when the stream didn't take all of it.
 */
static int write_quoted_text(const char *text, FILE *stream) {
  const char *rest = text;
  const char *opening = "'";
  int result = 0;
  do {
    size_t length = measure_piece(rest);
    size_t control_length = utf8_measure_control(&rest[length]);
    const char *later = &rest[length + control_length];
    const char *space = (control_length > 0) ? " " : "";
    const char *closing = (*later == '\0') ? "'" : "";
    result = fprintf(stream, "%s%.*s%s%s", opening, (int)length, rest, space, closing);
    opening = "";
    rest = later;
  } while (result >= 0 && *rest != '\0');
  return result;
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
    length = write_quoted_text(entry->address, stream);
  } else {
    length = fprintf(stream, "<%zu bytes>", entry->size);
  }
  return (length < 0) ? DATASET_WRITE_FAILED : DATASET_OK;
}
