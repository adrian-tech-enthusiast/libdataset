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
 * @file encoders.c
 * @brief The three steps from numbers to vectors: each one is a function for dataset_encode().
 */

#include <stddef.h>
#include <num_array.h>
#include <str_number.h>
#include "../include/dataset_encoders.h"
#include "alphabet.h"
#include "objects.h"

/**
 * Encode an integer as a text of decimal digits, for dataset_encode().
 *
 * @param const struct data_entry *entry
 *   The entry with the integer.
 * @param struct data_entries *encoded
 *   The collection that gets one entry with the text.
 * @param void *context
 *   Not used: the digits need no settings.
 *
 * @return enum dataset_status
 *   DATASET_OK, or DATASET_BAD_ARGUMENT for an entry of another type.
 */
static enum dataset_status encode_number(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  (void)context;
  const int *number = data_entry_int(entry);
  if (number == NULL) {
    return DATASET_BAD_ARGUMENT;
  }
  char digits[STR_INT_TEXT_SIZE];
  str_write_int(*number, digits);
  data_entries_add_text(encoded, digits);
  return DATASET_OK;
}

/** {@inheritdoc} */
enum dataset_status dataset_numbers_to_texts(const struct dataset *numbers, struct dataset **texts_out) {
  return dataset_encode(numbers, encode_number, NULL, texts_out);
}

/**
 * Encode a text as the tokens of its characters, for dataset_encode().
 *
 * @param const struct data_entry *entry
 *   The entry with the text.
 * @param struct data_entries *encoded
 *   The collection that gets one entry for each character.
 * @param void *context
 *   The alphabet, a const struct alphabet *.
 *
 * @return enum dataset_status
 *   DATASET_OK, DATASET_BAD_ARGUMENT for an entry of another type, or DATASET_NOT_IN_ALPHABET.
 */
static enum dataset_status encode_text(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  const struct alphabet *alphabet = context;
  const char *text = data_entry_text(entry);
  if (text == NULL) {
    return DATASET_BAD_ARGUMENT;
  }
  for (size_t i = 0; text[i] != '\0'; i++) {
    int token = dataset_internal_find_token(alphabet, text[i]);
    if (token == ALPHABET_NO_TOKEN) {
      return DATASET_NOT_IN_ALPHABET;
    }
    data_entries_add_int(encoded, token);
  }
  return DATASET_OK;
}

/** {@inheritdoc} */
enum dataset_status dataset_texts_to_tokens(const struct dataset *texts, const char *alphabet, struct dataset **tokens_out) {
  if (tokens_out == NULL) {
    return DATASET_BAD_ARGUMENT;
  }
  *tokens_out = NULL;
  struct alphabet characters;
  enum dataset_status status = dataset_internal_read_alphabet(alphabet, &characters);
  if (status != DATASET_OK) {
    return status;
  }
  struct dataset *tokens = NULL;
  status = dataset_encode(texts, encode_text, &characters, &tokens);
  if (tokens != NULL) {
    tokens->class_count = characters.size;
  }
  *tokens_out = tokens;
  return status;
}

/** {@inheritdoc} */
enum dataset_status dataset_set_class_count(struct dataset *tokens, size_t class_count) {
  if (tokens == NULL || class_count == 0) {
    return DATASET_BAD_ARGUMENT;
  }
  tokens->class_count = class_count;
  return DATASET_OK;
}

/** {@inheritdoc} */
size_t dataset_count_classes(const struct dataset *tokens) {
  return (tokens == NULL) ? 0 : tokens->class_count;
}

/**
 * Encode a token as a vector with one 1, for dataset_encode().
 *
 * @param const struct data_entry *entry
 *   The entry with the token.
 * @param struct data_entries *encoded
 *   The collection that gets one entry with the vector.
 * @param void *context
 *   The number of classes, a const size_t *.
 *
 * @return enum dataset_status
 *   DATASET_OK, DATASET_BAD_ARGUMENT for an entry of another type, or DATASET_NOT_IN_ALPHABET.
 */
static enum dataset_status encode_token(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  const size_t *class_count = context;
  const int *token = data_entry_int(entry);
  if (token == NULL) {
    return DATASET_BAD_ARGUMENT;
  }
  if (*token < 0 || (size_t)*token >= *class_count) {
    return DATASET_NOT_IN_ALPHABET;
  }
  double *values = data_internal_add_empty_vector(encoded, *class_count);
  if (values != NULL) {
    num_clear(values, *class_count);
    values[*token] = 1.0;
  }
  return DATASET_OK;
}

/** {@inheritdoc} */
enum dataset_status dataset_tokens_to_vectors(const struct dataset *tokens, struct dataset **vectors_out) {
  if (vectors_out == NULL) {
    return DATASET_BAD_ARGUMENT;
  }
  *vectors_out = NULL;
  size_t class_count = dataset_count_classes(tokens);
  if (class_count == 0) {
    return DATASET_BAD_ARGUMENT;
  }
  return dataset_encode(tokens, encode_token, &class_count, vectors_out);
}
