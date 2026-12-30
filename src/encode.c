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
 * @brief The way from one dataset to a new one: every entry of every row goes through one
 *   function, which is the program's own or one of encoders.c.
 */

#include <errno.h>
#include <stddef.h>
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
 * @return int
 *   0 on success; 1 with the reason in errno, or 0 there when the encoder left none.
 */
static int encode_entries(const struct encoder *encoder, const struct data_entries *raw_entries, struct data_entries *encoded_entries) {
  for (int i = 0; i < raw_entries->size; i++) {
    // An older reason would pass for that of the encoder.
    errno = 0;
    if (encoder->encode_entry(raw_entries->entries[i], encoded_entries, encoder->context) != 0) {
      return 1;
    }
  }
  return 0;
}

/**
 * Encode a row into a new one.
 *
 * @param const struct encoder *encoder
 *   The encoder.
 * @param const struct data_row *raw_row
 *   The row.
 * @param struct dataset *encoded_dataset
 *   The dataset that gets the new row, also when an entry fails: so the row is destroyed with it.
 *
 * @return int
 *   0 on success; 1 with the reason in errno, as encode_entries() leaves it.
 */
static int encode_row(const struct encoder *encoder, const struct data_row *raw_row, struct dataset *encoded_dataset) {
  // Most encoders add one entry for each place, so the new row begins with room for as many.
  struct data_row *row = data_row_create(raw_row->inputs->size, raw_row->outputs->size);

  // Only a missing row is refused: there are no more rows than in the raw dataset.
  if (dataset_add_row(encoded_dataset, row) != 0) {
    errno = ENOMEM;
    return 1;
  }
  row->inputs->size = 0;
  row->outputs->size = 0;
  if (encode_entries(encoder, raw_row->inputs, row->inputs) != 0) {
    return 1;
  }
  return encode_entries(encoder, raw_row->outputs, row->outputs);
}

/**
 * Encode every row of a dataset. The first one that fails ends it.
 *
 * @param const struct encoder *encoder
 *   The encoder.
 * @param const struct dataset *raw_dataset
 *   The dataset.
 * @param struct dataset *encoded_dataset
 *   The dataset that gets the new rows.
 *
 * @return int
 *   0 on success; 1 with the reason in errno, as encode_entries() leaves it.
 */
static int encode_rows(const struct encoder *encoder, const struct dataset *raw_dataset, struct dataset *encoded_dataset) {
  for (const struct data_row *raw_row = raw_dataset->first; raw_row != NULL; raw_row = raw_row->next) {
    if (encode_row(encoder, raw_row, encoded_dataset) != 0) {
      return 1;
    }
  }
  return 0;
}

/**
 * Say why there is no new dataset.
 *
 * @param int reason
 *   The reason, a value of errno.
 *
 * @return struct dataset*
 *   NULL, with the reason in errno.
 */
static struct dataset* refuse(int reason) {
  errno = reason;
  return NULL;
}

/** {@inheritdoc} */
struct dataset* dataset_encode(const struct dataset *raw_dataset, data_entry_encode_function encode_entry, void *context) {
  int earlier_errno = errno;
  if (raw_dataset == NULL || encode_entry == NULL) {
    return refuse(EINVAL);
  }
  struct dataset *encoded_dataset = dataset_create();
  if (encoded_dataset == NULL) {
    return refuse(ENOMEM);
  }
  const struct encoder encoder = {.encode_entry = encode_entry, .context = context};
  if (encode_rows(&encoder, raw_dataset, encoded_dataset) != 0) {
    // The function that destroys a value can be the program's own and change errno.
    int reason = errno;
    dataset_destroy(encoded_dataset);
    return refuse((reason == 0) ? EINVAL : reason);
  }
  errno = earlier_errno;
  return encoded_dataset;
}
