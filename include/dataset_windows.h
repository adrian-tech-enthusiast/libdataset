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
 * @file dataset_windows.h
 * @brief Cut a series into windows, counted back from its end.
 *
 * A model that learns from a long series gets it in windows of one length. They are counted back
 * from the newest item, so that the newest items are always in a window of the full length. Each
 * item stands in exactly one window, and only the oldest window may be shorter. A series of 10 with
 * the length 4 has the windows 0 to 1, 2 to 5 and 6 to 9.
 *
 * To go through the windows in a random order, fill an array with num_fill_places() of libnum, and
 * hand it to prng_shuffle_sizes() of libprng. Nothing here needs memory.
 */

#ifndef DATASET_WINDOWS_H
#define DATASET_WINDOWS_H

#include <stddef.h>
#include "dataset_status_codes.h"

/**
 * How a series is cut.
 */
struct dataset_windows {

  /**
   * The number of items in the series. It may be 0.
   *
   * @var size_t item_count.
   */
  size_t item_count;

  /**
   * The number of items in a window, at least 1.
   *
   * @var size_t window_length.
   */
  size_t window_length;
};

/**
 * One window: a run of items.
 */
struct dataset_window {

  /**
   * The place of its first item in the series, from 0.
   *
   * @var size_t start.
   */
  size_t start;

  /**
   * How many items it has, from 1 to the window length.
   *
   * @var size_t count.
   */
  size_t count;
};

/**
 * Tell how many windows a series has.
 *
 * @param const struct dataset_windows *windows
 *   How the series is cut.
 * @param size_t *count_out
 *   Receives the number of windows, which is 0 for a series without items, and after a refusal. It
 *   may be one of the two sizes, because it is written last.
 *
 * @return enum dataset_status
 *   DATASET_OK, or DATASET_BAD_ARGUMENT for a NULL and for a window length of 0.
 */
enum dataset_status dataset_count_windows(const struct dataset_windows *windows, size_t *count_out);

/**
 * Find one window of a series.
 *
 * @param const struct dataset_windows *windows
 *   How the series is cut.
 * @param size_t index
 *   The place of the window, from 0 for the oldest one, which may be shorter.
 * @param struct dataset_window *window_out
 *   Receives the window. After a refusal it has no items, and a start of SIZE_MAX.
 *
 * @return enum dataset_status
 *   DATASET_OK, or DATASET_BAD_ARGUMENT for a NULL, a window length of 0, and an index that is not
 *   below the number of windows.
 */
enum dataset_status dataset_find_window(const struct dataset_windows *windows, size_t index, struct dataset_window *window_out);

#endif // DATASET_WINDOWS_H
