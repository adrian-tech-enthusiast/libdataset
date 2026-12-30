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
 * @file dataset_unit_tests.c
 * @brief The tests of the rows and of the dataset that has them.
 *
 * It reads objects.h because of one limit: a dataset has at most INT_MAX rows, and nobody has the
 * memory for so many. So a test writes this size into the dataset itself.
 */

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <allocator_counter.h>
#include <test.h>
#include "../include/dataset.h"
#include "../src/objects.h"
#include "counted_value.h"
#include "dataset_unit_tests.h"
#include "notation.h"

/**
 * The room for the name of a check.
 */
#define NAME_SIZE 128

/**
 * Create a row whose one input counts how often it is destroyed.
 *
 * @param int *destroyed_count
 *   The counter.
 *
 * @return struct data_row*
 *   The row, or NULL without memory.
 */
static struct data_row* create_counted_row(int *destroyed_count) {
  struct data_row *row = data_row_create(1, 0);
  struct data_entries *inputs = data_row_inputs(row);
  struct data_entry *entry = counted_value_create(destroyed_count);
  if (data_entries_set(inputs, 0, entry) != 0) {
    data_row_destroy(row);
    return NULL;
  }
  return row;
}

/**
 * Check the two collections of a new row.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_new_row(void) {
  struct data_row *row = data_row_create(2, 3);
  const struct data_entries *inputs = data_row_inputs(row);
  const struct data_entries *outputs = data_row_outputs(row);
  int has_places = data_entries_size(inputs) == 2 && data_entries_size(outputs) == 3;
  int failure_count = unit_test_report("data_row_create()", has_places, "2 inputs and 3 outputs");
  int is_alone = row != NULL && data_row_next(row) == NULL && data_row_previous(row) == NULL;
  failure_count += unit_test_report("data_row_create()", is_alone, "a new row has no neighbors");
  data_row_destroy(row);

  struct data_row *empty_row = data_row_create(0, 0);
  failure_count += unit_test_report("data_row_create()", empty_row != NULL, "a row without inputs and outputs");
  data_row_destroy(empty_row);
  return failure_count;
}

/**
 * Check rows with a negative number of inputs or of outputs.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_negative_counts(void) {
  static const int counts[][2] = {{-1, 1}, {1, -1}, {INT_MIN, 0}, {0, INT_MIN}};
  const struct allocator_counter *counter = allocator_counter_of_program();
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(counts) / sizeof(counts[0]); i++) {
    size_t earlier_count = allocator_counter_calls(counter);
    struct data_row *row = data_row_create(counts[i][0], counts[i][1]);
    size_t call_count = allocator_counter_calls(counter);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "refuses %d inputs and %d outputs before the first request for memory", counts[i][0], counts[i][1]); // Every int fits.
    failure_count += unit_test_report("data_row_create()", row == NULL && call_count == earlier_count, name);
    data_row_destroy(row);
  }
  return failure_count;
}

/**
 * Check what the functions give for NULL.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_missing_objects(void) {
  int has_collection = data_row_inputs(NULL) != NULL || data_row_outputs(NULL) != NULL;
  int has_neighbor = data_row_next(NULL) != NULL || data_row_previous(NULL) != NULL;
  int failure_count = unit_test_report("the functions of a row", has_collection == 0 && has_neighbor == 0, "NULL has nothing");
  int has_row = dataset_first_row(NULL) != NULL || dataset_last_row(NULL) != NULL;
  int size = dataset_size(NULL);
  failure_count += unit_test_report("the functions of a dataset", has_row == 0 && size == 0, "NULL has no rows");
  data_row_destroy(NULL);
  dataset_destroy(NULL);
  return failure_count;
}

/**
 * Check that rows stand in the order in which they are added.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_order(void) {
  struct dataset *data = notation_make("");
  int failure_count = notation_check("a new dataset", data, "");
  dataset_destroy(data);
  data = notation_make("1>2");
  failure_count += notation_check("one row", data, "1>2");
  dataset_destroy(data);
  data = notation_make("1 2>3;4>5 6;>");
  failure_count += notation_check("three rows", data, "1 2>3;4>5 6;>");
  dataset_destroy(data);
  return failure_count;
}

/**
 * Check rows that are refused, and who destroys them.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_refused_rows(void) {
  int destroyed_count = 0;
  struct data_row *row = create_counted_row(&destroyed_count);
  int status = dataset_add_row(NULL, row);
  int failure_count = unit_test_report("dataset_add_row()", status == 1 && destroyed_count == 1, "without a dataset, the row is destroyed");
  struct dataset *data = notation_make("1>2");
  status = dataset_add_row(data, NULL);
  failure_count += unit_test_report("dataset_add_row()", status == 1, "refuses a row that is NULL");
  if (data == NULL) {
    return failure_count + unit_test_report("notation_make()", 0, "there is no dataset for the count");
  }

  // Only the size says that there are so many rows.
  data->size = INT_MAX;
  row = create_counted_row(&destroyed_count);
  status = dataset_add_row(data, row);
  failure_count += unit_test_report("dataset_add_row()", status == 1 && destroyed_count == 2, "refuses one row more than an int counts, and destroys it");
  data->size = 1;
  failure_count += notation_check("no refusal changes the dataset", data, "1>2");
  dataset_destroy(data);
  return failure_count;
}

/**
 * Check that a row is in one dataset only, and only once.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_taken_rows(void) {
  struct dataset *data = notation_make("1>;2>;3>");
  struct dataset *single_data = notation_make("4>");
  struct data_row *first_row = dataset_first_row(data);
  struct data_row *middle_row = data_row_next(first_row);
  struct data_row *last_row = dataset_last_row(data);
  struct data_row *single_row = dataset_first_row(single_data);
  int accepted_count = (dataset_add_row(data, first_row) == 0);
  accepted_count += (dataset_add_row(data, middle_row) == 0);
  accepted_count += (dataset_add_row(data, last_row) == 0);
  accepted_count += (dataset_add_row(single_data, single_row) == 0);
  int failure_count = unit_test_report("dataset_add_row()", accepted_count == 0, "refuses each row that the dataset has");
  accepted_count = (dataset_add_row(single_data, middle_row) == 0);
  accepted_count += (dataset_add_row(data, single_row) == 0);
  accepted_count += (dataset_add_row(NULL, single_row) == 0);
  failure_count += unit_test_report("dataset_add_row()", accepted_count == 0, "refuses a row of another dataset, also its only one");
  failure_count += notation_check("the rows stay in the first dataset", data, "1>;2>;3>");
  failure_count += notation_check("the row stays in the other dataset", single_data, "4>");
  dataset_destroy(data);
  dataset_destroy(single_data);
  return failure_count;
}

/**
 * Check a dataset whose rows are destroyed one by one, and which gets a new one then.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_destroyed_rows(void) {
  struct dataset *data = notation_make("1>;2>;3>;4>");
  struct data_row *first_row = dataset_first_row(data);
  struct data_row *middle_row = data_row_next(first_row);
  data_row_destroy(middle_row);
  int failure_count = notation_check("without a row in the middle", data, "1>;3>;4>");
  data_row_destroy(first_row);
  failure_count += notation_check("without the first row", data, "3>;4>");
  struct data_row *last_row = dataset_last_row(data);
  data_row_destroy(last_row);
  failure_count += notation_check("without the last row", data, "3>");
  struct data_row *only_row = dataset_first_row(data);
  data_row_destroy(only_row);
  failure_count += notation_check("without the only row", data, "");
  struct data_row *new_row = data_row_create(1, 0);
  int status = dataset_add_row(data, new_row);
  failure_count += unit_test_report("dataset_add_row()", status == 0, "takes a row after the others are gone");
  failure_count += notation_check("with a new row", data, "_>");
  dataset_destroy(data);
  return failure_count;
}

/** {@inheritdoc} */
int run_dataset_unit_tests(void) {
  int failure_count = check_new_row();
  failure_count += check_negative_counts();
  failure_count += check_missing_objects();
  failure_count += check_order();
  failure_count += check_refused_rows();
  failure_count += check_taken_rows();
  failure_count += check_destroyed_rows();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
