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
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <matrixmath.h>
#include <strutils.h>
#include <test.h>
#include "notation.h"

/**
 * Make a text entry.
 *
 * @param const char *token
 *   The text between its two quotes.
 * @param size_t length
 *   The number of characters with the quotes.
 *
 * @return struct data_entry*
 *   The entry, or NULL without memory.
 */
static struct data_entry* make_text(const char *token, size_t length) {
  char *text = st_copy_characters(token + 1, length - 2);
  struct data_entry *entry = data_entry_create_text(text);
  allocator_free(text);
  return entry;
}

/**
 * Make a vector entry.
 *
 * @param const char *token
 *   The digits between two brackets, each one a value.
 * @param size_t length
 *   The number of characters with the brackets.
 *
 * @return struct data_entry*
 *   The entry, or NULL without memory.
 */
static struct data_entry* make_vector(const char *token, size_t length) {
  struct vector *vector = vector_create((int)length - 2);
  for (size_t i = 1; vector != NULL && i < length - 1; i++) {
    vector->items[i - 1] = token[i] - '0';
  }
  return data_entry_create_vector(vector);
}

/**
 * Make an entry.
 *
 * @param const char *token
 *   Its text, which isn't that of an empty place.
 * @param size_t length
 *   The number of characters.
 *
 * @return struct data_entry*
 *   The entry, or NULL without memory.
 */
static struct data_entry* make_entry(const char *token, size_t length) {
  if (token[0] == '\'') {
    return make_text(token, length);
  }
  if (token[0] == '[') {
    return make_vector(token, length);
  }
  if (token[0] == '#') {
    void *block = allocator_allocate(1, 1);
    return data_entry_create(block, NULL);
  }
  long number = strtol(token, NULL, 10);
  return data_entry_create_int((int)number);
}

/**
 * Count the entries of one side of a row.
 *
 * @param const char *side
 *   The entries.
 * @param size_t length
 *   The number of characters.
 *
 * @return int
 *   The number of entries.
 */
static int count_entries(const char *side, size_t length) {
  int count = (length > 0) ? 1 : 0;
  for (size_t i = 0; i < length; i++) {
    count += (side[i] == ' ');
  }
  return count;
}

/**
 * Fill a collection with entries.
 *
 * @param struct data_entries *entries
 *   The collection, with a place for each one.
 * @param const char *side
 *   The entries.
 * @param size_t length
 *   The number of characters.
 *
 * @return int
 *   How many entries couldn't be made.
 */
static int fill_entries(struct data_entries *entries, const char *side, size_t length) {
  int failure_count = 0;
  int index = 0;
  size_t start = 0;
  while (start < length) {
    size_t token_length = strcspn(side + start, " >;");
    if (side[start] != '_') {
      struct data_entry *entry = make_entry(side + start, token_length);
      failure_count += data_entries_set(entries, index, entry);
    }
    index++;
    start += token_length + 1;
  }
  return failure_count;
}

/**
 * Make a row, and add it to a dataset.
 *
 * @param struct dataset *data
 *   The dataset.
 * @param const char *notation
 *   The text of the row, and what follows it.
 *
 * @return int
 *   0 on success, otherwise another number.
 */
static int add_row(struct dataset *data, const char *notation) {
  size_t input_length = strcspn(notation, ">");
  const char *output_side = notation + input_length + 1;
  size_t output_length = strcspn(output_side, ";");
  int input_count = count_entries(notation, input_length);
  int output_count = count_entries(output_side, output_length);
  struct data_row *row = data_row_create(input_count, output_count);
  struct data_entries *inputs = data_row_inputs(row);
  struct data_entries *outputs = data_row_outputs(row);
  int failure_count = fill_entries(inputs, notation, input_length);
  failure_count += fill_entries(outputs, output_side, output_length);
  return failure_count + dataset_add_row(data, row);
}

/** {@inheritdoc} */
struct dataset* notation_make(const char *notation) {
  struct dataset *data = dataset_create();
  int failure_count = (data == NULL);
  const char *rest = notation;
  while (*rest != '\0' && failure_count == 0) {
    failure_count += add_row(data, rest);
    rest += strcspn(rest, ";");
    rest += strspn(rest, ";");
  }
  if (failure_count != 0) {
    dataset_destroy(data);
    return NULL;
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
  (void)st_copy_start(piece, SIZE_MAX, text + length, NOTATION_SIZE - length); // A text that is cut off is like no right one.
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
  for (int i = 0; i < vector->count; i++) {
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
 *   The entry, or NULL for an empty place.
 */
static void append_entry(char *text, const struct data_entry *entry) {
  const int *number = data_entry_int(entry);
  const char *own_text = data_entry_text(entry);
  const struct vector *vector = data_entry_vector(entry);
  if (entry == NULL) {
    append(text, "_");
  } else if (number != NULL) {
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
    append(text, "#");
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
  int size = data_entries_size(entries);
  for (int i = 0; i < size; i++) {
    if (i > 0) {
      append(text, " ");
    }
    const struct data_entry *entry = data_entries_get(entries, i);
    append_entry(text, entry);
  }
}

/** {@inheritdoc} */
void notation_write_entries(const struct data_entries *entries, char *text) {
  text[0] = '\0';
  append_entries(text, entries);
}

/**
 * Tell whether the links of a dataset lead over all its rows, in both directions.
 *
 * @param const struct dataset *data
 *   The dataset.
 *
 * @return int
 *   1 when they do, otherwise 0.
 */
static int is_linked(const struct dataset *data) {
  int count = 0;
  const struct data_row *previous = NULL;
  for (const struct data_row *row = dataset_first_row(data); row != NULL; row = data_row_next(row)) {
    if (data_row_previous(row) != previous) {
      return 0;
    }
    previous = row;
    count++;
  }
  return dataset_last_row(data) == previous && dataset_size(data) == count;
}

/** {@inheritdoc} */
void notation_write(const struct dataset *data, char *text) {
  text[0] = '\0';
  if (data == NULL) {
    append(text, "no dataset");
    return;
  }
  for (const struct data_row *row = dataset_first_row(data); row != NULL; row = data_row_next(row)) {
    if (data_row_previous(row) != NULL) {
      append(text, ";");
    }
    const struct data_entries *inputs = data_row_inputs(row);
    const struct data_entries *outputs = data_row_outputs(row);
    append_entries(text, inputs);
    append(text, ">");
    append_entries(text, outputs);
  }
  if (!is_linked(data)) {
    append(text, "(broken)");
  }
}

/** {@inheritdoc} */
int notation_check(const char *name, const struct dataset *data, const char *expected) {
  char actual[NOTATION_SIZE];
  notation_write(data, actual);
  return unit_test_text(name, actual, expected);
}
