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
 * @file status_unit_tests.c
 * @brief The tests of the sentences for the statuses.
 */

#include <stddef.h>
#include <test.h>
#include "../include/dataset_status_codes.h"
#include "status_unit_tests.h"

/**
 * A status and its sentence.
 */
struct status_case {

  /**
   * What it is, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The status.
   *
   * @var enum dataset_status status.
   */
  enum dataset_status status;

  /**
   * Its sentence.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Every status, and the numbers right before and behind them, which are none.
 */
static const struct status_case status_cases[] = {
  {"the sentence for DATASET_OK", DATASET_OK, "It worked."},
  {"the sentence for DATASET_BAD_ARGUMENT", DATASET_BAD_ARGUMENT, "The call is wrong: something is missing, there is no such row or window, an entry has another type, a value already stands in the collection that gets it, or an alphabet has a character twice."},
  {"the sentence for DATASET_NO_MEMORY", DATASET_NO_MEMORY, "There is not enough memory."},
  {"the sentence for DATASET_NOT_FINITE", DATASET_NOT_FINITE, "A score is infinite or NaN."},
  {"the sentence for DATASET_NOT_IN_ALPHABET", DATASET_NOT_IN_ALPHABET, "A character isn't in the alphabet, or a token isn't below the number of classes."},
  {"the sentence for DATASET_WRITE_FAILED", DATASET_WRITE_FAILED, "The text can't be written: the stream didn't take it."},
  {"the sentence for DATASET_CALLBACK_FAILED", DATASET_CALLBACK_FAILED, "A function of the program said that it failed."},
  {"the sentence for the number behind them", (enum dataset_status)(DATASET_CALLBACK_FAILED + 1), "This number is no status of libdataset."},
  {"the sentence for the number before them", (enum dataset_status)-1, "This number is no status of libdataset."},
};

/** {@inheritdoc} */
size_t run_status_unit_tests(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(status_cases) / sizeof(status_cases[0]); i++) {
    const char *text = dataset_status_text(status_cases[i].status);
    failure_count += unit_test_text(status_cases[i].name, text, status_cases[i].expected);
  }
  return failure_count;
}
