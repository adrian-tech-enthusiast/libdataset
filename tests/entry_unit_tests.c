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
 * @brief The tests of one entry.
 */

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <matrixmath.h>
#include <test.h>
#include "../include/dataset.h"
#include "counted_value.h"
#include "entry_unit_tests.h"

/**
 * The room for the name of a check.
 */
#define NAME_SIZE 64

/**
 * Count the kinds that an entry says to have.
 *
 * @param const struct data_entry *entry
 *   The entry, or NULL.
 *
 * @return int
 *   How many of the four getters give a value.
 */
static int count_kinds(const struct data_entry *entry) {
  int count = (data_entry_int(entry) != NULL);
  count += (data_entry_text(entry) != NULL);
  count += (data_entry_vector(entry) != NULL);
  count += (data_entry_value(entry) != NULL);
  return count;
}

/**
 * Check entries with integers.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_integers(void) {
  static const int values[] = {0, 42, -7, INT_MAX, INT_MIN};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
    struct data_entry *entry = data_entry_create_int(values[i]);
    const int *value = data_entry_int(entry);
    int is_right = value != NULL && *value == values[i] && count_kinds(entry) == 1;
    data_entry_destroy(entry);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "%d, and no other kind", values[i]); // Every int fits.
    failure_count += unit_test_report("data_entry_create_int()", is_right, name);
  }
  return failure_count;
}

/**
 * Check entries with texts.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_texts(void) {
  char original[] = "abc";
  struct data_entry *entry = data_entry_create_text(original);
  original[0] = 'x';
  const char *text = data_entry_text(entry);
  int failure_count = unit_test_text("a text is a copy", text, "abc");
  int kind_count = count_kinds(entry);
  failure_count += unit_test_report("data_entry_create_text()", kind_count == 1, "a text is no other kind");
  data_entry_destroy(entry);

  struct data_entry *empty_entry = data_entry_create_text("");
  const char *empty_text = data_entry_text(empty_entry);
  failure_count += unit_test_text("an empty text", empty_text, "");
  data_entry_destroy(empty_entry);

  struct data_entry *missing_entry = data_entry_create_text(NULL);
  failure_count += unit_test_report("data_entry_create_text()", missing_entry == NULL, "NULL is refused");
  data_entry_destroy(missing_entry);
  return failure_count;
}

/**
 * Check that no entry takes a vector that isn't whole.
 *
 * @param struct vector *vector
 *   The vector. The call destroys it.
 * @param int count
 *   The count that it gets before the call.
 * @param const char *name
 *   The name of the check.
 *
 * @return int
 *   The number of checks that failed: 0 or 1.
 */
static int check_refused_vector(struct vector *vector, int count, const char *name) {
  if (vector == NULL) {
    return unit_test_report("data_entry_create_vector()", 0, name);
  }
  vector->count = count;
  struct data_entry *entry = data_entry_create_vector(vector);
  int is_refused = (entry == NULL);
  data_entry_destroy(entry);
  return unit_test_report("data_entry_create_vector()", is_refused, name);
}

/**
 * Check entries with vectors. The memory of each group is counted, so a refused vector that stays
 * is noticed.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_vectors(void) {
  struct vector *vector = vector_create_with_value(2, 0.5);
  struct data_entry *entry = data_entry_create_vector(vector);
  const struct vector *value = data_entry_vector(entry);
  int is_right = value != NULL && value == vector && count_kinds(entry) == 1;
  int failure_count = unit_test_report("data_entry_create_vector()", is_right, "the entry has the vector itself, and no other kind");
  data_entry_destroy(entry);

  struct data_entry *missing_entry = data_entry_create_vector(NULL);
  failure_count += unit_test_report("data_entry_create_vector()", missing_entry == NULL, "NULL is refused");
  data_entry_destroy(missing_entry);

  struct vector *bare_vector = allocator_allocate_zeroed(1, sizeof(*bare_vector));
  failure_count += check_refused_vector(bare_vector, 0, "a vector that was only set to 0 is refused, and destroyed");
  struct vector *hollow_vector = allocator_allocate_zeroed(1, sizeof(*hollow_vector));
  failure_count += check_refused_vector(hollow_vector, 1, "a vector with a count of 1 and no values is refused, and destroyed");
  struct vector *short_vector = vector_create(2);
  failure_count += check_refused_vector(short_vector, 0, "a vector with a count of 0 is refused, and destroyed");
  return failure_count;
}

/**
 * Check entries with values of the test's own.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_own_values(void) {
  int destroyed_count = 0;
  struct data_entry *entry = counted_value_create(&destroyed_count);
  const void *value = data_entry_value(entry);
  int is_right = value == &destroyed_count && count_kinds(entry) == 1 && destroyed_count == 0;
  int failure_count = unit_test_report("data_entry_create()", is_right, "the entry has the value itself, and no other kind");
  data_entry_destroy(entry);
  failure_count += unit_test_report("data_entry_destroy()", destroyed_count == 1, "destroys the value once, with its own function");

  void *block = allocator_allocate(1, 1);
  struct data_entry *block_entry = data_entry_create(block, NULL);
  failure_count += unit_test_report("data_entry_create()", block_entry != NULL, "without a function, a block of liballocator is freed");
  data_entry_destroy(block_entry);

  struct data_entry *missing_entry = data_entry_create(NULL, NULL);
  failure_count += unit_test_report("data_entry_create()", missing_entry == NULL, "a value that is NULL is refused");
  data_entry_destroy(missing_entry);
  return failure_count;
}

/** {@inheritdoc} */
int run_entry_unit_tests(void) {
  int failure_count = check_integers();
  failure_count += check_texts();
  failure_count += check_vectors();
  failure_count += check_own_values();
  int kind_count = count_kinds(NULL);
  failure_count += unit_test_report("the functions that give a value", kind_count == 0, "NULL has none");
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
