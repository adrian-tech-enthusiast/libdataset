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
 * @file status_codes.c
 * @brief The sentences for the statuses.
 */

#include "../include/dataset_status_codes.h"

/** {@inheritdoc} */
const char* dataset_status_text(enum dataset_status status) {
  switch (status) {
    case DATASET_OK:
      return "It worked.";
    case DATASET_BAD_ARGUMENT:
      return "The call is wrong: something is missing, there is no such row or window, an entry has another type, a value already stands in the collection that gets it, or an alphabet has a character twice.";
    case DATASET_NO_MEMORY:
      return "There is not enough memory.";
    case DATASET_NOT_FINITE:
      return "A score is infinite or NaN.";
    case DATASET_NOT_IN_ALPHABET:
      return "A character isn't in the alphabet, or a token isn't below the number of classes.";
    case DATASET_WRITE_FAILED:
      return "The text can't be written: the stream didn't take it.";
    case DATASET_CALLBACK_FAILED:
      return "A function of the program said that it failed.";
    default:
      return "This number is no status of libdataset.";
  }
}
