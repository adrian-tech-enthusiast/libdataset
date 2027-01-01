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
 * @file text_matrix.c
 * @brief One text as a matrix, and a matrix as a text.
 */

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <allocator.h>
#include <matrixmath.h>
#include <num_array.h>
#include "../include/dataset_encoders.h"
#include "alphabet.h"

/**
 * Set the 1 of each character.
 *
 * @param const char *text
 *   The text.
 * @param const struct alphabet *alphabet
 *   The alphabet.
 * @param struct matrix *vectors
 *   The matrix, with a row for each character, a column for each token, and 0 everywhere. NULL when
 *   there was no memory for it.
 *
 * @return enum dataset_status
 *   DATASET_OK, DATASET_NO_MEMORY without a matrix, or DATASET_NOT_IN_ALPHABET.
 */
static enum dataset_status set_characters(const char *text, const struct alphabet *alphabet, struct matrix *vectors) {
  if (vectors == NULL) {
    return DATASET_NO_MEMORY;
  }
  for (size_t i = 0; i < vectors->row_count; i++) {
    int token = dataset_internal_find_token(alphabet, text[i]);
    if (token == ALPHABET_NO_TOKEN) {
      return DATASET_NOT_IN_ALPHABET;
    }
    double *row = matrix_get_row(vectors, i);
    row[token] = 1.0;
  }
  return DATASET_OK;
}

/** {@inheritdoc} */
enum dataset_status dataset_encode_text(const char *text, const char *alphabet, struct matrix **vectors_out) {
  if (vectors_out == NULL) {
    return DATASET_BAD_ARGUMENT;
  }
  *vectors_out = NULL;
  struct alphabet characters;
  enum dataset_status status = dataset_internal_read_alphabet(alphabet, &characters);
  if (status != DATASET_OK || text == NULL || text[0] == '\0') {
    return DATASET_BAD_ARGUMENT;
  }
  size_t length = strlen(text);
  struct matrix *vectors = matrix_create(length, characters.size);
  status = set_characters(text, &characters, vectors);
  if (status != DATASET_OK) {
    matrix_destroy(&vectors);
  }
  *vectors_out = vectors;
  return status;
}

/**
 * Tell whether a matrix has a column for each character of an alphabet.
 *
 * @param const struct matrix *scores
 *   The matrix, or NULL.
 * @param const char *alphabet
 *   The alphabet, or NULL.
 *
 * @return bool
 *   true when it has, and at least one row; false also for a wrong alphabet.
 */
static bool has_right_columns(const struct matrix *scores, const char *alphabet) {
  struct alphabet characters;
  enum dataset_status status = dataset_internal_read_alphabet(alphabet, &characters);
  return status == DATASET_OK && matrix_has_values(scores) && scores->column_count == characters.size;
}

/**
 * Write the character with the largest value of each row.
 *
 * @param const struct matrix *scores
 *   The values.
 * @param const char *alphabet
 *   The alphabet, with a character for each column.
 * @param char *text_out
 *   Receives a character for each row, and the end of the text.
 *
 * @return enum dataset_status
 *   DATASET_OK, or DATASET_NOT_FINITE.
 */
static enum dataset_status write_characters(const struct matrix *scores, const char *alphabet, char *text_out) {
  size_t count = scores->column_count;
  for (size_t i = 0; i < scores->row_count; i++) {
    const double *row = matrix_view_row(scores, i);

    // A row that has only NaN has no largest value. Of several equal ones, it is the first.
    size_t place = 0;
    if (!num_has_largest(row, &place, count) || !num_are_finite(row, count)) {
      return DATASET_NOT_FINITE;
    }
    text_out[i] = alphabet[place];
  }
  text_out[scores->row_count] = '\0';
  return DATASET_OK;
}

/** {@inheritdoc} */
enum dataset_status dataset_decode_text(const struct matrix *scores, const char *alphabet, char **text_out) {
  if (text_out == NULL) {
    return DATASET_BAD_ARGUMENT;
  }
  *text_out = NULL;
  if (!has_right_columns(scores, alphabet)) {
    return DATASET_BAD_ARGUMENT;
  }

  // Each row has a value in memory, so the number of rows and 1 more is a right size.
  char *text = allocator_allocate(scores->row_count + 1, sizeof(*text));
  if (text == NULL) {
    return DATASET_NO_MEMORY;
  }
  enum dataset_status status = write_characters(scores, alphabet, text);
  if (status != DATASET_OK) {
    allocator_free(text);
    return status;
  }
  *text_out = text;
  return DATASET_OK;
}
