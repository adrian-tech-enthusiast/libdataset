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
 * @file windows.c
 * @brief A series in windows, counted back from its end.
 */

#include <stddef.h>
#include <stdint.h>
#include <num_size.h>
#include "../include/dataset_windows.h"

/** {@inheritdoc} */
enum dataset_status dataset_count_windows(const struct dataset_windows *windows, size_t *count_out) {
  if (count_out == NULL) {
    return DATASET_BAD_ARGUMENT;
  }
  if (windows == NULL || windows->window_length == 0) {
    *count_out = 0;
    return DATASET_BAD_ARGUMENT;
  }

  // The place may be one of the two sizes, so nothing is written before they are read.
  *count_out = num_divide_up(windows->item_count, windows->window_length);
  return DATASET_OK;
}

/** {@inheritdoc} */
enum dataset_status dataset_find_window(const struct dataset_windows *windows, size_t index, struct dataset_window *window_out) {
  if (window_out == NULL) {
    return DATASET_BAD_ARGUMENT;
  }
  *window_out = (struct dataset_window){.start = SIZE_MAX, .count = 0};
  size_t window_count = 0;
  enum dataset_status status = dataset_count_windows(windows, &window_count);
  if (status != DATASET_OK || index >= window_count) {
    return DATASET_BAD_ARGUMENT;
  }

  // The windows behind this one are all full. Only the oldest one can begin before the series does,
  // and then it is shorter.
  size_t length = windows->window_length;
  size_t end = windows->item_count - (window_count - 1 - index) * length;
  size_t start = (end > length) ? end - length : 0;
  *window_out = (struct dataset_window){.start = start, .count = end - start};
  return DATASET_OK;
}
