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
 * @file windows_unit_tests.c
 * @brief The tests of a series in windows.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <prng.h>
#include <test.h>
#include "../include/dataset_windows.h"
#include "windows_unit_tests.h"

/**
 * The most windows that a case names.
 */
#define MOST_WINDOWS 4

/**
 * The pairs of a series and a window length that come from a generator.
 */
#define PAIR_COUNT 1000

/**
 * A series, a window length, and its windows.
 */
struct windows_case {

  /**
   * What the series shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * How the series is cut.
   *
   * @var struct dataset_windows windows.
   */
  struct dataset_windows windows;

  /**
   * The number of windows.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * The windows, from the oldest one on.
   *
   * @var struct dataset_window expected[MOST_WINDOWS].
   */
  struct dataset_window expected[MOST_WINDOWS];
};

/**
 * The series with their windows.
 */
static const struct windows_case cases[] = {
  {.name = "a series of 10 in windows of 4", .windows = {.item_count = 10, .window_length = 4}, .count = 3, .expected = {{0, 2}, {2, 4}, {6, 4}}},
  {.name = "a series that divides evenly", .windows = {.item_count = 12, .window_length = 4}, .count = 3, .expected = {{0, 4}, {4, 4}, {8, 4}}},
  {.name = "one item more than three windows", .windows = {.item_count = 13, .window_length = 4}, .count = 4, .expected = {{0, 1}, {1, 4}, {5, 4}, {9, 4}}},
  {.name = "one item less than three windows", .windows = {.item_count = 11, .window_length = 4}, .count = 3, .expected = {{0, 3}, {3, 4}, {7, 4}}},
  {.name = "a series without items", .windows = {.item_count = 0, .window_length = 4}, .count = 0},
  {.name = "a series of one item", .windows = {.item_count = 1, .window_length = 4}, .count = 1, .expected = {{0, 1}}},
  {.name = "a series that is shorter than a window", .windows = {.item_count = 3, .window_length = 4}, .count = 1, .expected = {{0, 3}}},
  {.name = "a series as long as a window", .windows = {.item_count = 4, .window_length = 4}, .count = 1, .expected = {{0, 4}}},
  {.name = "windows of one item", .windows = {.item_count = 3, .window_length = 1}, .count = 3, .expected = {{0, 1}, {1, 1}, {2, 1}}},
  {.name = "the longest window for a short series", .windows = {.item_count = 2, .window_length = SIZE_MAX}, .count = 1, .expected = {{0, 2}}},
  {.name = "the longest series in one window", .windows = {.item_count = SIZE_MAX, .window_length = SIZE_MAX}, .count = 1, .expected = {{0, SIZE_MAX}}},
  {.name = "the longest series in two windows", .windows = {.item_count = SIZE_MAX, .window_length = SIZE_MAX - 1}, .count = 2, .expected = {{0, 1}, {1, SIZE_MAX - 1}}},
};

/**
 * Tell whether a window that was refused shows it: it has no items, and a start behind every one.
 *
 * @param const struct dataset_window *window
 *   The window.
 *
 * @return bool
 *   true when it does.
 */
static bool is_refused_window(const struct dataset_window *window) {
  return window->start == SIZE_MAX && window->count == 0;
}

/**
 * Check the windows of a series, and that there is none behind the last one.
 *
 * @param const struct windows_case *test
 *   The case.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_case(const struct windows_case *test) {
  unit_test_begin_case(test->name);
  size_t count = SIZE_MAX;
  enum dataset_status status = dataset_count_windows(&test->windows, &count);
  size_t failure_count = unit_test_report("dataset_count_windows()", "takes the series", status == DATASET_OK);
  failure_count += unit_test_size("the number of windows", count, test->count);
  size_t right_count = 0;
  for (size_t i = 0; i < test->count; i++) {
    struct dataset_window window = {.start = 7, .count = 7};
    status = dataset_find_window(&test->windows, i, &window);
    right_count += status == DATASET_OK && window.start == test->expected[i].start && window.count == test->expected[i].count;
  }
  failure_count += unit_test_size("the right windows", right_count, test->count);
  const size_t missing_places[] = {test->count, SIZE_MAX};
  for (size_t i = 0; i < 2; i++) {
    struct dataset_window window = {.start = 7, .count = 7};
    status = dataset_find_window(&test->windows, missing_places[i], &window);
    bool is_refused = is_refused_window(&window);
    failure_count += unit_test_report("dataset_find_window()", (i == 0) ? "refuses the place behind the last window" : "refuses the place SIZE_MAX", status == DATASET_BAD_ARGUMENT && is_refused);
  }
  unit_test_end_case();
  return failure_count;
}

/**
 * Tell whether each item of a series stands in exactly one window: every window begins where the
 * one before it ends, the last one ends with the series, and only the first one may be shorter.
 *
 * @param const struct dataset_windows *windows
 *   How the series is cut.
 *
 * @return bool
 *   true when each one does.
 */
static bool has_each_item_once(const struct dataset_windows *windows) {
  size_t count = 0;
  enum dataset_status status = dataset_count_windows(windows, &count);
  size_t end = 0;
  size_t wrong_count = (status == DATASET_OK) ? 0 : 1;
  for (size_t i = 0; i < count; i++) {
    struct dataset_window window = {.start = 0, .count = 0};
    status = dataset_find_window(windows, i, &window);
    bool has_right_length = (i == 0) ? window.count >= 1 && window.count <= windows->window_length : window.count == windows->window_length;
    wrong_count += (status == DATASET_OK && window.start == end && has_right_length) ? 0 : 1;
    end = window.start + window.count;
  }
  return wrong_count == 0 && end == windows->item_count;
}

/**
 * Check 1,000 random pairs of a series and a window length.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_random_pairs(void) {
  struct prng prng = prng_start(113);
  size_t right_count = 0;
  size_t uneven_count = 0;
  for (size_t i = 0; i < PAIR_COUNT; i++) {
    uint64_t item_count = prng_next_below(&prng, 2000);
    uint64_t shorter_length = prng_next_below(&prng, 100);
    const struct dataset_windows windows = {.item_count = item_count, .window_length = shorter_length + 1};
    right_count += has_each_item_once(&windows) ? 1 : 0;
    uneven_count += (windows.item_count % windows.window_length != 0) ? 1 : 0;
  }
  size_t failure_count = unit_test_size("random series whose items each stand in one window", right_count, PAIR_COUNT);
  failure_count += unit_test_report("random series", "most of them don't divide evenly", uneven_count > PAIR_COUNT / 2);
  return failure_count;
}

/**
 * Count the windows into the place of a size that the count needs.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_shared_places(void) {
  struct dataset_windows windows = {.item_count = 10, .window_length = 4};
  enum dataset_status status = dataset_count_windows(&windows, &windows.item_count);
  bool is_right = (status == DATASET_OK && windows.item_count == 3 && windows.window_length == 4);
  size_t failure_count = unit_test_report("dataset_count_windows()", "writes into the place of the item count", is_right);

  windows = (struct dataset_windows){.item_count = 10, .window_length = 4};
  status = dataset_count_windows(&windows, &windows.window_length);
  is_right = (status == DATASET_OK && windows.item_count == 10 && windows.window_length == 3);
  return failure_count + unit_test_report("dataset_count_windows()", "writes into the place of the window length", is_right);
}

/**
 * Check the calls that are refused.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refusals(void) {
  const struct dataset_windows right_windows = {.item_count = 10, .window_length = 4};
  const struct dataset_windows endless_windows = {.item_count = 10, .window_length = 0};
  const struct dataset_windows *const wrong_windows[] = {NULL, &endless_windows};
  size_t right_count = 0;
  for (size_t i = 0; i < 2; i++) {
    size_t count = 7;
    struct dataset_window window = {.start = 7, .count = 7};
    right_count += dataset_count_windows(wrong_windows[i], &count) == DATASET_BAD_ARGUMENT && count == 0;
    enum dataset_status status = dataset_find_window(wrong_windows[i], 0, &window);
    bool is_refused = is_refused_window(&window);
    right_count += status == DATASET_BAD_ARGUMENT && is_refused;
  }
  right_count += (dataset_count_windows(&right_windows, NULL) == DATASET_BAD_ARGUMENT);
  right_count += (dataset_find_window(&right_windows, 0, NULL) == DATASET_BAD_ARGUMENT);
  return unit_test_size("calls for windows that are refused", right_count, 6);
}

/** {@inheritdoc} */
size_t run_windows_unit_tests(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_case(&cases[i]);
  }
  failure_count += check_random_pairs();
  failure_count += check_shared_places();
  failure_count += check_refusals();
  return failure_count;
}
