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
 * @file counted_value.h
 * @brief A value of the test's own that counts how often it is destroyed.
 */

#ifndef COUNTED_VALUE_H
#define COUNTED_VALUE_H

#include "../include/dataset.h"

/**
 * Create an entry over a counter.
 *
 * @param int *destroyed_count
 *   The counter, which grows by 1 each time that the value is destroyed.
 *
 * @return struct data_entry*
 *   The entry, or NULL without memory.
 */
struct data_entry* counted_value_create(int *destroyed_count);

#endif // COUNTED_VALUE_H
