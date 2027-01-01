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
 * @file encode.c
 * @brief The way from one dataset to a new one: every entry goes through one function.
 */

#include <stddef.h>
#include "../include/dataset_encoders.h"
#include "objects.h"

/**
 * A function that encodes entries, and what it gets with each call.
 */
struct encoder {

  /**
   * The function, as for dataset_encode().
   *
   * @var data_entry_encode_function encode_entry.
   */
  data_entry_encode_function encode_entry;

  /**
   * What the program gave for it.
   *
   * @var void *context.
   */
  void *context;
};

/**
 * Encode each entry of a collection. The first one that fails ends it.
 *
 * @param const struct encoder *encoder
 *   The encoder.
 * @param const struct data_entries *raw_entries
 *   The collection.
 * @param struct data_entries *encoded_entries
 *   The collection of the new row that gets the encoded entries.
 *
 * @return enum dataset_status
 *   DATASET_OK, or what the function gave, which is DATASET_CALLBACK_FAILED for a number that is no
 *   status. An entry that the new row could not take is found when the row is added.
 */
static enum dataset_status encode_entries(const struct encoder *encoder, const struct data_entries *raw_entries, struct data_entries *encoded_entries) {
  for (size_t i = 0; i < raw_entries->count; i++) {
    enum dataset_status status = encoder->encode_entry(&raw_entries->items[i], encoded_entries, encoder->context);
    if (status != DATASET_OK) {
      // The program's function can give any number. One that is no status says only that it failed.
      unsigned int number = (unsigned int)status;
      return (number < DATASET_CALLBACK_FAILED) ? status : DATASET_CALLBACK_FAILED;
    }
  }
  return DATASET_OK;
}

/**
 * Encode every row of a dataset. The first one that fails ends it.
 *
 * @param const struct encoder *encoder
 *   The encoder.
 * @param const struct dataset *raw
 *   The dataset.
 * @param struct dataset *encoded
 *   The dataset that gets the new rows.
 *
 * @return enum dataset_status
 *   DATASET_OK, or why an entry can't be encoded or a row can't be added.
 */
static enum dataset_status encode_rows(const struct encoder *encoder, const struct dataset *raw, struct dataset *encoded) {
  struct data_row *const *raw_rows = raw->rows.items;
  struct data_row *draft = &encoded->draft.row;
  for (size_t i = 0; i < raw->rows.count; i++) {
    enum dataset_status status = encode_entries(encoder, &raw_rows[i]->inputs, &draft->inputs);
    if (status == DATASET_OK) {
      status = encode_entries(encoder, &raw_rows[i]->outputs, &draft->outputs);
    }
    if (status == DATASET_OK) {
      status = dataset_internal_add_draft(encoded);
    }
    if (status != DATASET_OK) {
      return status;
    }
  }
  return DATASET_OK;
}

/** {@inheritdoc} */
enum dataset_status dataset_encode(const struct dataset *raw, data_entry_encode_function encode_entry, void *context, struct dataset **encoded_out) {
  if (encoded_out == NULL) {
    return DATASET_BAD_ARGUMENT;
  }
  *encoded_out = NULL;
  if (raw == NULL || encode_entry == NULL) {
    return DATASET_BAD_ARGUMENT;
  }
  struct dataset *encoded = dataset_create();
  if (encoded == NULL) {
    return DATASET_NO_MEMORY;
  }
  const struct encoder encoder = {.encode_entry = encode_entry, .context = context};
  enum dataset_status status = encode_rows(&encoder, raw, encoded);
  if (status != DATASET_OK) {
    dataset_destroy(&encoded);
    return status;
  }
  *encoded_out = encoded;
  return DATASET_OK;
}
