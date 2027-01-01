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
 * @file entry_unit_tests.c
 * @brief The tests of one entry: its value is a copy, and only the call for its type gives it.
 */

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <matrixmath.h>
#include <test.h>
#include "../include/dataset.h"
#include "entry_unit_tests.h"

/**
 * The room for the name of a check.
 */
#define NAME_SIZE 64

/**
 * A value of the test's own.
 */
struct point {

  /**
   * How far to the right it is.
   *
   * @var int right.
   */
  int right;

  /**
   * How far up it is.
   *
   * @var double up.
   */
  double up;
};

/**
 * Check how many of the four calls give a value.
 *
 * @param const char *name
 *   What the entry is, for the line of the check.
 * @param const struct data_entry *entry
 *   The entry. When it has bytes, it is a struct point.
 * @param size_t expected
 *   How many it has to be.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_type_count(const char *name, const struct data_entry *entry, size_t expected) {
  size_t count = (data_entry_int(entry) != NULL);
  count += (data_entry_text(entry) != NULL);
  count += (data_entry_vector(entry) != NULL);
  count += (data_entry_bytes(entry, sizeof(struct point)) != NULL);
  return unit_test_size(name, count, expected);
}

/**
 * Check integers.
 *
 * @param struct data_entries *entries
 *   A collection without entries.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_integers(struct data_entries *entries) {
  static const int values[] = {0, 42, -7, INT_MAX, INT_MIN};
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
    data_entries_add_int(entries, values[i]);
    const struct data_entry *entry = data_entries_at(entries, i);
    const int *value = data_entry_int(entry);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "the integer %d", values[i]); // Every int fits, here and below.
    failure_count += unit_test_report(name, "is the value of its entry", value != NULL && *value == values[i]);
    (void)snprintf(name, sizeof(name), "the integer %d has one type", values[i]);
    failure_count += check_type_count(name, entry, 1);
  }
  return failure_count;
}

/**
 * Check texts.
 *
 * @param struct data_entries *entries
 *   A collection without entries.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_texts(struct data_entries *entries) {
  char original[] = "abc";
  data_entries_add_text(entries, original);
  original[0] = 'x';
  data_entries_add_text(entries, "");
  const struct data_entry *entry = data_entries_at(entries, 0);
  const char *text = data_entry_text(entry);
  size_t failure_count = unit_test_text("a text is a copy", text, "abc");
  failure_count += check_type_count("a text has one type", entry, 1);
  const void *bytes = data_entry_bytes(entry, sizeof(original));
  failure_count += unit_test_null("the bytes of a text", bytes);
  const struct data_entry *empty_entry = data_entries_at(entries, 1);
  const char *empty_text = data_entry_text(empty_entry);
  failure_count += unit_test_text("an empty text", empty_text, "");
  return failure_count + check_type_count("an empty text has one type", empty_entry, 1);
}

/**
 * Check a vector.
 *
 * @param struct data_entries *entries
 *   A collection without entries.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_vectors(struct data_entries *entries) {
  double original[] = {0.5, 0.1, -3.0};
  static const double expected[] = {0.5, 0.1, -3.0};
  data_entries_add_vector(entries, original, 3);
  original[1] = 7.0;
  const struct data_entry *entry = data_entries_at(entries, 0);
  const struct vector *vector = data_entry_vector(entry);
  if (vector == NULL) {
    return unit_test_report("a vector", "is the value of its entry", false);
  }
  size_t failure_count = unit_test_size("the number of values of a vector", vector->count, 3);
  failure_count += unit_test_identical("a vector is a copy", vector->items, expected, 3);
  const void *bytes = data_entry_bytes(entry, sizeof(original));
  failure_count += unit_test_null("the bytes of a vector", bytes);
  return failure_count + check_type_count("a vector has one type", entry, 1);
}

/**
 * Check bytes of the test's own.
 *
 * @param struct data_entries *entries
 *   A collection without entries.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_bytes(struct data_entries *entries) {
  struct point original = {.right = 3, .up = 0.1};
  data_entries_add_bytes(entries, &original, sizeof(original));
  original.right = 9;
  const struct data_entry *entry = data_entries_at(entries, 0);
  const struct point *point = data_entry_bytes(entry, sizeof(*point));
  bool is_right = point != NULL && point->right == 3;
  size_t failure_count = unit_test_report("bytes of the test's own", "are a copy", is_right);
  failure_count += check_type_count("bytes have one type", entry, 1);
  const void *shorter = data_entry_bytes(entry, sizeof(*point) - 1);
  failure_count += unit_test_null("bytes for a size that is too small by 1", shorter);
  const void *longer = data_entry_bytes(entry, sizeof(*point) + 1);
  failure_count += unit_test_null("bytes for a size that is too large by 1", longer);
  const void *nothing = data_entry_bytes(entry, 0);
  return failure_count + unit_test_null("bytes for a size of 0", nothing);
}

/** {@inheritdoc} */
size_t run_entry_unit_tests(void) {
  size_t (*const checks[])(struct data_entries *entries) = {check_integers, check_texts, check_vectors, check_bytes};
  size_t failure_count = check_type_count("NULL has no value", NULL, 0);
  for (size_t i = 0; i < sizeof(checks) / sizeof(checks[0]); i++) {
    struct data_row *row = data_row_create();
    struct data_entries *entries = data_row_get_inputs(row);
    failure_count += checks[i](entries);
    data_row_destroy(&row);
  }
  return failure_count;
}
