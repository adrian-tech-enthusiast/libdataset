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
 * @file counted_value.c
 * @brief A value of the test's own that counts how often it is destroyed.
 */

#include "counted_value.h"

/**
 * Count one more end of a value, in place of destroying it.
 *
 * @param void *value
 *   The counter.
 */
static void count_end(void *value) {
  int *destroyed_count = value;
  (*destroyed_count)++;
}

/** {@inheritdoc} */
struct data_entry* counted_value_create(int *destroyed_count) {
  return data_entry_create(destroyed_count, count_end);
}
