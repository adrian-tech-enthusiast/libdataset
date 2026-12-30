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
 * @file entries_unit_tests.c
 * @brief The tests of a collection.
 *
 * It reads objects.h because of one limit: a collection has at most INT_MAX places, and nobody has
 * the memory for so many. So a test writes this size into the collection itself.
 */

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <test.h>
#include "../include/dataset.h"
#include "../src/objects.h"
#include "counted_value.h"
#include "entries_unit_tests.h"
#include "notation.h"

/**
 * The room for the name of a check.
 */
#define NAME_SIZE 96

/**
 * How many entries the test of a growing collection adds: more than two enlargements of its array
 * give room for.
 */
#define ADDED_COUNT 40

/**
 * Compare a collection with a text.
 *
 * @param const char *name
 *   Which check it is.
 * @param const struct data_entries *entries
 *   The collection.
 * @param const char *expected
 *   The text of the collection that is expected.
 *
 * @return int
 *   The number of checks that failed: 0 or 1.
 */
static int check_entries(const char *name, const struct data_entries *entries, const char *expected) {
  char actual[NOTATION_SIZE];
  notation_write_entries(entries, actual);
  return unit_test_text(name, actual, expected);
}

/**
 * Set a new integer.
 *
 * @param struct data_entries *entries
 *   The collection, or NULL.
 * @param int index
 *   The place.
 * @param int value
 *   The integer.
 *
 * @return int
 *   What data_entries_set() gives.
 */
static int set_integer(struct data_entries *entries, int index, int value) {
  struct data_entry *entry = data_entry_create_int(value);
  return data_entries_set(entries, index, entry);
}

/**
 * Check the sizes that a collection can have.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_sizes(void) {
  static const char *const expected[] = {"", "_", "_ _ _"};
  static const int sizes[] = {0, 1, 3};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
    struct data_row *row = data_row_create(sizes[i], 0);
    const struct data_entries *entries = data_row_inputs(row);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "a collection with %d places", sizes[i]); // Every int fits.
    int is_right = entries != NULL && data_entries_size(entries) == sizes[i];
    failure_count += unit_test_report("data_entries_size()", is_right, name);
    failure_count += check_entries(name, entries, expected[i]);
    data_row_destroy(row);
  }
  int size = data_entries_size(NULL);
  return failure_count + unit_test_report("data_entries_size()", size == 0, "NULL has no places");
}

/**
 * Check entries that find their place, and an earlier entry that leaves it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_places(void) {
  struct data_row *row = data_row_create(3, 0);
  struct data_entries *entries = data_row_inputs(row);
  int wrong_count = (set_integer(entries, 0, 5) != 0);
  wrong_count += (set_integer(entries, 2, 7) != 0);
  int failure_count = check_entries("the first and the last place", entries, "5 _ 7");
  int destroyed_count = 0;
  struct data_entry *counted_entry = counted_value_create(&destroyed_count);
  wrong_count += (data_entries_set(entries, 1, counted_entry) != 0);
  wrong_count += (destroyed_count != 0);
  wrong_count += (set_integer(entries, 1, 6) != 0);
  failure_count += unit_test_report("data_entries_set()", wrong_count == 0 && destroyed_count == 1, "destroys the entry that was there");
  failure_count += check_entries("another entry at the same place", entries, "5 6 7");
  data_row_destroy(row);
  return failure_count;
}

/**
 * Check places that a collection doesn't have.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_missing_places(void) {
  static const int indexes[] = {-1, 2, INT_MAX, INT_MIN};
  struct data_row *row = data_row_create(2, 0);
  struct data_entries *entries = data_row_inputs(row);
  int wrong_count = (set_integer(entries, 0, 5) != 0);
  int failure_count = unit_test_report("data_entries_set()", wrong_count == 0, "an entry for the tests of places");
  for (size_t i = 0; i < sizeof(indexes) / sizeof(indexes[0]); i++) {
    int destroyed_count = 0;
    struct data_entry *entry = counted_value_create(&destroyed_count);
    int status = data_entries_set(entries, indexes[i], entry);
    const struct data_entry *found_entry = data_entries_get(entries, indexes[i]);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "refuses the place %d, and destroys the entry", indexes[i]); // Every int fits, here and below.
    failure_count += unit_test_report("data_entries_set()", status == 1 && destroyed_count == 1, name);
    (void)snprintf(name, sizeof(name), "has nothing at the place %d", indexes[i]);
    failure_count += unit_test_report("data_entries_get()", found_entry == NULL, name);
  }
  failure_count += check_entries("no refusal changes the collection", entries, "5 _");
  data_row_destroy(row);
  return failure_count;
}

/**
 * Check what is refused because a pointer is NULL.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_missing_objects(void) {
  int destroyed_count = 0;
  struct data_entry *entry = counted_value_create(&destroyed_count);
  int status = data_entries_set(NULL, 0, entry);
  int failure_count = unit_test_report("data_entries_set()", status == 1 && destroyed_count == 1, "without a collection, the entry is destroyed");
  const struct data_entry *found_entry = data_entries_get(NULL, 0);
  failure_count += unit_test_report("data_entries_get()", found_entry == NULL, "gives nothing without a collection");
  struct data_row *row = data_row_create(1, 0);
  struct data_entries *entries = data_row_inputs(row);
  int wrong_count = (set_integer(entries, 0, 5) != 0);
  status = data_entries_set(entries, 0, NULL);
  failure_count += unit_test_report("data_entries_set()", wrong_count == 0 && status == 1, "refuses an entry that is NULL");
  failure_count += check_entries("the entry before it stays", entries, "5");
  data_row_destroy(row);
  return failure_count;
}

/**
 * Check that an entry stands in one place only.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_taken_entry(void) {
  int destroyed_count = 0;
  struct data_entry *entry = counted_value_create(&destroyed_count);
  struct data_row *row = data_row_create(2, 1);
  struct data_entries *entries = data_row_inputs(row);
  struct data_entries *other_entries = data_row_outputs(row);
  int first_status = data_entries_set(entries, 0, entry);
  int same_status = data_entries_set(entries, 0, entry);
  int next_status = data_entries_set(entries, 1, entry);
  int other_status = data_entries_set(other_entries, 0, entry);
  int outside_status = data_entries_set(NULL, 0, entry);
  int failure_count = unit_test_report("data_entries_set()", first_status == 0 && same_status == 1, "refuses an entry that stands at this place");
  failure_count += unit_test_report("data_entries_set()", next_status == 1 && other_status == 1, "refuses an entry that stands at another place");
  failure_count += unit_test_report("data_entries_set()", outside_status == 1 && destroyed_count == 0, "leaves the entry where it is");
  failure_count += check_entries("the first place", entries, "# _");
  failure_count += check_entries("the other collection", other_entries, "_");

  // Now the entry leaves its place on its own.
  data_entry_destroy(entry);
  failure_count += check_entries("an entry that is destroyed leaves an empty place", entries, "_ _");
  data_row_destroy(row);
  return failure_count + unit_test_report("data_entry_destroy()", destroyed_count == 1, "and its collection doesn't destroy it again");
}

/**
 * Add a new integer.
 *
 * @param struct data_entries *entries
 *   The collection, or NULL.
 * @param int value
 *   The integer.
 *
 * @return int
 *   What data_entries_add() gives.
 */
static int add_integer(struct data_entries *entries, int value) {
  struct data_entry *entry = data_entry_create_int(value);
  return data_entries_add(entries, entry);
}

/**
 * Check entries that are added behind the places that a collection has.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_added_entries(void) {
  struct data_row *row = data_row_create(2, 0);
  struct data_entries *inputs = data_row_inputs(row);
  struct data_entries *outputs = data_row_outputs(row);
  int wrong_count = (add_integer(inputs, 5) != 0);
  wrong_count += (add_integer(inputs, 6) != 0);
  wrong_count += (add_integer(outputs, 7) != 0);
  int failure_count = unit_test_report("data_entries_add()", wrong_count == 0, "takes three entries");
  failure_count += check_entries("an added entry comes behind the empty places", inputs, "_ _ 5 6");
  failure_count += check_entries("an entry in a collection that had no places", outputs, "7");
  wrong_count = (set_integer(inputs, 3, 8) != 0);
  failure_count += unit_test_report("data_entries_set()", wrong_count == 0, "reaches a place that was added");
  failure_count += check_entries("another entry at an added place", inputs, "_ _ 5 8");
  data_row_destroy(row);
  return failure_count;
}

/**
 * Check a collection whose array gets larger several times, and so can move.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_growth(void) {
  struct data_row *row = data_row_create(0, 0);
  struct data_entries *entries = data_row_inputs(row);
  int destroyed_count = 0;
  struct data_entry *early_entry = counted_value_create(&destroyed_count);
  int wrong_count = (data_entries_add(entries, early_entry) != 0);
  for (int i = 1; i < ADDED_COUNT; i++) {
    wrong_count += (add_integer(entries, i) != 0);
  }
  wrong_count += (data_entries_size(entries) != ADDED_COUNT);
  for (int i = 1; i < ADDED_COUNT; i++) {
    const struct data_entry *entry = data_entries_get(entries, i);
    const int *value = data_entry_int(entry);
    wrong_count += (value == NULL || *value != i);
  }
  int failure_count = unit_test_report("data_entries_add()", wrong_count == 0, "each of 40 entries stands at its place");

  // The entry has its place in the array of today, and not in the one that it came into.
  data_entry_destroy(early_entry);
  const struct data_entry *found_entry = data_entries_get(entries, 0);
  int is_empty = found_entry == NULL && data_entries_size(entries) == ADDED_COUNT;
  failure_count += unit_test_report("data_entry_destroy()", is_empty != 0 && destroyed_count == 1, "empties the first place of a collection that has grown");
  data_row_destroy(row);
  return failure_count + unit_test_report("data_row_destroy()", destroyed_count == 1, "a place that was emptied has nothing left to destroy");
}

/**
 * Destroy nothing, but leave a reason in errno, as a function of a program can.
 *
 * @param void *value
 *   The counter of the calls.
 */
static void count_with_error(void *value) {
  int *destroyed_count = value;
  (*destroyed_count)++;
  errno = EIO;
}

/**
 * Add an entry that has to be refused and destroyed, and check the reason.
 *
 * @param struct data_entries *entries
 *   The collection, or NULL.
 * @param int expected_reason
 *   The reason that is expected.
 * @param const char *name
 *   Which check it is.
 *
 * @return int
 *   The number of checks that failed: 0 or 1.
 */
static int check_refused_entry(struct data_entries *entries, int expected_reason, const char *name) {
  int destroyed_count = 0;
  struct data_entry *entry = data_entry_create(&destroyed_count, count_with_error);
  int status = data_entries_add(entries, entry);
  int reason = errno;
  int is_right = status == 1 && reason == expected_reason && destroyed_count == 1;
  return unit_test_report("data_entries_add()", is_right, name);
}

/**
 * Check what a collection doesn't add.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_refused_additions(void) {
  struct data_row *row = data_row_create(1, 0);
  struct data_entries *entries = data_row_inputs(row);
  if (entries == NULL) {
    return unit_test_report("data_row_create()", 0, "there is no collection for the additions");
  }
  int failure_count = check_refused_entry(NULL, EINVAL, "without a collection, the entry is destroyed");
  errno = 0;
  int status = data_entries_add(NULL, NULL);
  int reason = errno;
  failure_count += unit_test_report("data_entries_add()", status == 1 && reason == EINVAL, "refuses two pointers that are NULL");
  errno = 0;
  status = data_entries_add(entries, NULL);
  reason = errno;
  failure_count += unit_test_report("data_entries_add()", status == 1 && reason == ENOMEM, "an entry that is NULL had no memory");

  // Only the size says that there are so many places. The last one is still allowed, so only the
  // entry is missing.
  entries->size = INT_MAX - 1;
  errno = 0;
  status = data_entries_add(entries, NULL);
  reason = errno;
  failure_count += unit_test_report("data_entries_add()", status == 1 && reason == ENOMEM, "the last place that an int counts isn't refused");
  entries->size = INT_MAX;
  failure_count += check_refused_entry(entries, ERANGE, "refuses one entry more than an int counts, and destroys it");
  entries->size = 1;
  failure_count += check_entries("no refusal adds a place", entries, "_");
  data_row_destroy(row);
  return failure_count;
}

/**
 * Check that an entry with a place isn't added a second time.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_taken_addition(void) {
  struct data_row *row = data_row_create(0, 0);
  struct data_entries *entries = data_row_inputs(row);
  struct data_entries *other_entries = data_row_outputs(row);
  struct data_entries *const targets[] = {entries, other_entries, NULL};
  int destroyed_count = 0;
  struct data_entry *entry = counted_value_create(&destroyed_count);
  int wrong_count = (data_entries_add(entries, entry) != 0);
  for (size_t i = 0; i < sizeof(targets) / sizeof(targets[0]); i++) {
    errno = 0;
    int status = data_entries_add(targets[i], entry);
    int reason = errno;
    wrong_count += (status != 1 || reason != EINVAL);
  }
  int failure_count = unit_test_report("data_entries_add()", wrong_count == 0 && destroyed_count == 0, "refuses an entry that has a place, and leaves it there");
  failure_count += check_entries("the collection that has the entry", entries, "#");
  failure_count += check_entries("the collection that doesn't get it", other_entries, "");
  data_row_destroy(row);
  return failure_count + unit_test_report("data_row_destroy()", destroyed_count == 1, "destroys the entry once");
}

/** {@inheritdoc} */
int run_entries_unit_tests(void) {
  int failure_count = check_sizes();
  failure_count += check_places();
  failure_count += check_missing_places();
  failure_count += check_missing_objects();
  failure_count += check_taken_entry();
  failure_count += check_added_entries();
  failure_count += check_growth();
  failure_count += check_refused_additions();
  failure_count += check_taken_addition();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
