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
 * @file dataset_status_codes.h
 * @brief How a call of libdataset ends. dataset.h includes this file.
 */

#ifndef DATASET_STATUS_CODES_H
#define DATASET_STATUS_CODES_H

/**
 * How a call ended.
 */
enum dataset_status {

  /**
   * It worked.
   */
  DATASET_OK = 0,

  /**
   * The call is wrong: something is missing, there is no such row or window, an entry has another
   * type than the step takes, a value already stands in the collection that gets it, or an alphabet
   * has a character twice.
   */
  DATASET_BAD_ARGUMENT = 1,

  /**
   * There is not enough memory.
   */
  DATASET_NO_MEMORY = 2,

  /**
   * A score is infinite or NaN.
   */
  DATASET_NOT_FINITE = 3,

  /**
   * A character isn't in the alphabet, or a token isn't below the number of classes. It is the
   * only status that a wrong text of a user can lead to.
   */
  DATASET_NOT_IN_ALPHABET = 4,

  /**
   * The stream didn't take the text.
   */
  DATASET_WRITE_FAILED = 5,

  /**
   * A function of the program said that it failed for a reason of its own.
   */
  DATASET_CALLBACK_FAILED = 6,
};

/**
 * Give the sentence for a status, for a message of the program.
 *
 * @param enum dataset_status status
 *   The status.
 *
 * @return const char*
 *   The sentence, in English and with its point. It stays as long as the program. A number that is
 *   no status has a sentence too, so the answer is never NULL.
 */
const char* dataset_status_text(enum dataset_status status);

#endif // DATASET_STATUS_CODES_H
