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
 * @file main.c
 * @brief The unit tests of libdataset.
 */

#include <stddef.h>
#include <allocator_counter_groups.h>
#include <test.h>
#include "allocation_unit_tests.h"
#include "dataset_unit_tests.h"
#include "encode_unit_tests.h"
#include "encoders_unit_tests.h"
#include "entries_unit_tests.h"
#include "entry_unit_tests.h"
#include "status_unit_tests.h"
#include "text_matrix_unit_tests.h"
#include "text_unit_tests.h"
#include "windows_unit_tests.h"

/**
 * Run every group. A group that leaves a block of memory or an open file fails.
 *
 * @return int
 *   EXIT_SUCCESS when every check passed, otherwise EXIT_FAILURE.
 */
int main(void) {
  static const struct unit_test_group groups[] = {
    {"one entry", run_entry_unit_tests, NULL},
    {"a collection", run_entries_unit_tests, NULL},
    {"rows and their dataset", run_dataset_unit_tests, NULL},
    {"texts for a person", run_text_unit_tests, NULL},
    {"the three steps", run_encoders_unit_tests, NULL},
    {"a program's own step", run_encode_unit_tests, NULL},
    {"a text as a matrix, and back", run_text_matrix_unit_tests, NULL},
    {"a series in windows", run_windows_unit_tests, NULL},
    {"the sentences for the statuses", run_status_unit_tests, NULL},
    {"missing memory", run_allocation_unit_tests, NULL},
  };
  return allocator_counter_run_groups(groups, sizeof(groups) / sizeof(groups[0]));
}
