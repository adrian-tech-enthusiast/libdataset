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
 * @file notation.c
 * @brief A dataset as one line of text: to make one, and to compare one.
 */

#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <matrixmath.h>
#include <str_copy.h>
#include <test.h>
#include "notation.h"

/**
 * Add a text to a collection.
 *
 * @param struct data_entries *entries
 *   The collection.
 * @param const char *token
 *   The text between its two quotes.
 * @param size_t length
 *   The number of characters with the quotes.
 */
static void add_text(struct data_entries *entries, const char *token, size_t length) {
  char text[NOTATION_SIZE];
  str_copy_characters_into(token + 1, length - 2, text, sizeof(text));
  data_entries_add_text(entries, text);
}

/**
 * Add a vector to a collection.
 *
 * @param struct data_entries *entries
 *   The collection.
 * @param const char *token
 *   The digits between two brackets, each one a value.
 * @param size_t length
 *   The number of characters with the brackets.
 */
static void add_vector(struct data_entries *entries, const char *token, size_t length) {
  double values[NOTATION_SIZE];
  for (size_t i = 1; i < length - 1; i++) {
    values[i - 1] = token[i] - '0';
  }
  data_entries_add_vector(entries, values, length - 2);
}

/**
 * Add an entry to a collection.
 *
 * @param struct data_entries *entries
 *   The collection.
 * @param const char *token
 *   The text of the entry.
 * @param size_t length
 *   The number of characters.
 */
static void add_entry(struct data_entries *entries, const char *token, size_t length) {
  if (token[0] == '\'') {
    add_text(entries, token, length);
  } else if (token[0] == '[') {
    add_vector(entries, token, length);
  } else if (token[0] == '#') {
    data_entries_add_bytes(entries, token, 1);
  } else {
    long number = strtol(token, NULL, 10);
    data_entries_add_int(entries, (int)number);
  }
}

/**
 * Add the entries of one side of a row.
 *
 * @param struct data_entries *entries
 *   The collection.
 * @param const char *side
 *   The entries.
 * @param size_t length
 *   The number of characters.
 */
static void add_side(struct data_entries *entries, const char *side, size_t length) {
  size_t start = 0;
  while (start < length) {
    size_t token_length = strcspn(side + start, " >;");
    add_entry(entries, side + start, token_length);
    start += token_length + 1;
  }
}

/**
 * Make a row, and add it to a dataset.
 *
 * @param struct dataset *data
 *   The dataset.
 * @param const char *notation
 *   The text of the row, and what follows it.
 *
 * @return enum dataset_status
 *   What dataset_add_row() gives.
 */
static enum dataset_status add_row(struct dataset *data, const char *notation) {
  size_t input_length = strcspn(notation, ">");
  const char *output_side = notation + input_length + 1;
  size_t output_length = strcspn(output_side, ";");
  struct data_row *row = data_row_create();
  struct data_entries *inputs = data_row_get_inputs(row);
  struct data_entries *outputs = data_row_get_outputs(row);
  add_side(inputs, notation, input_length);
  add_side(outputs, output_side, output_length);
  return dataset_add_row(data, &row);
}

/** {@inheritdoc} */
struct dataset* notation_make(const char *notation) {
  struct dataset *data = dataset_create();
  enum dataset_status status = (data == NULL) ? DATASET_NO_MEMORY : DATASET_OK;
  const char *rest = notation;
  while (*rest != '\0' && status == DATASET_OK) {
    status = add_row(data, rest);
    rest += strcspn(rest, ";");
    rest += strspn(rest, ";");
  }
  if (status != DATASET_OK) {
    dataset_destroy(&data);
  }
  return data;
}

/**
 * Add a piece to a text. What has no room is cut off.
 *
 * @param char *text
 *   The text, with NOTATION_SIZE bytes of room.
 * @param const char *piece
 *   The piece.
 */
static void append(char *text, const char *piece) {
  size_t length = strlen(text);
  str_copy_text_into(piece, text + length, NOTATION_SIZE - length);
}

/**
 * Add a vector to a text, with one digit for each value.
 *
 * @param char *text
 *   The text.
 * @param const struct vector *vector
 *   The vector.
 */
static void append_vector(char *text, const struct vector *vector) {
  append(text, "[");
  for (size_t i = 0; i < vector->count; i++) {
    // Each value of a test is one digit.
    int value = (int)vector->items[i];
    const char digit[] = {(char)('0' + value), '\0'};
    append(text, digit);
  }
  append(text, "]");
}

/**
 * Add an entry to a text.
 *
 * @param char *text
 *   The text.
 * @param const struct data_entry *entry
 *   The entry.
 */
static void append_entry(char *text, const struct data_entry *entry) {
  const int *number = data_entry_int(entry);
  const char *own_text = data_entry_text(entry);
  const struct vector *vector = data_entry_vector(entry);
  const char *byte = data_entry_bytes(entry, 1);
  if (number != NULL) {
    char digits[16];
    (void)snprintf(digits, sizeof(digits), "%d", *number); // Every int fits.
    append(text, digits);
  } else if (own_text != NULL) {
    append(text, "'");
    append(text, own_text);
    append(text, "'");
  } else if (vector != NULL) {
    append_vector(text, vector);
  } else {
    append(text, (byte != NULL && *byte == '#') ? "#" : "(unknown)");
  }
}

/**
 * Add the entries of a collection to a text.
 *
 * @param char *text
 *   The text.
 * @param const struct data_entries *entries
 *   The collection.
 */
static void append_entries(char *text, const struct data_entries *entries) {
  size_t count = data_entries_count(entries);
  for (size_t i = 0; i < count; i++) {
    if (i > 0) {
      append(text, " ");
    }
    const struct data_entry *entry = data_entries_at(entries, i);
    append_entry(text, entry);
  }
}

/** {@inheritdoc} */
void notation_write(const struct dataset *data, char text_out[NOTATION_SIZE]) {
  text_out[0] = '\0';
  if (data == NULL) {
    append(text_out, "no dataset");
    return;
  }
  size_t row_count = dataset_count_rows(data);
  for (size_t i = 0; i < row_count; i++) {
    if (i > 0) {
      append(text_out, ";");
    }
    const struct data_row *row = dataset_row_at(data, i);
    const struct data_entries *inputs = data_row_view_inputs(row);
    const struct data_entries *outputs = data_row_view_outputs(row);
    append_entries(text_out, inputs);
    append(text_out, ">");
    append_entries(text_out, outputs);
  }
  if (dataset_row_at(data, row_count) != NULL) {
    append(text_out, "(broken)");
  }
}

/** {@inheritdoc} */
size_t notation_check(const char *name, const struct dataset *data, const char *expected) {
  char actual[NOTATION_SIZE];
  notation_write(data, actual);
  return unit_test_text(name, actual, expected);
}

/** {@inheritdoc} */
size_t notation_check_entries(const char *name, const struct data_entries *entries, const char *expected) {
  char actual[NOTATION_SIZE] = "";
  append_entries(actual, entries);
  return unit_test_text(name, actual, expected);
}
