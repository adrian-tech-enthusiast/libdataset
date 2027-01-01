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
 * @brief The tests of rows and of the dataset that has them.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <allocator_counter.h>
#include <test.h>
#include "../include/dataset.h"
#include "dataset_unit_tests.h"
#include "notation.h"

/**
 * The rows of a large dataset.
 */
#define MANY_COUNT 1000

/**
 * The rows that the first block of a list has room for.
 */
#define FIRST_ROOM 16

/**
 * The values of a long row.
 */
#define LONG_COUNT 50

/**
 * Check what the calls give for NULL.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_missing_objects(void) {
  const struct data_entries *inputs = data_row_get_inputs(NULL);
  const struct data_entries *outputs = data_row_get_outputs(NULL);
  size_t failure_count = unit_test_report("NULL", "has no collections to fill", inputs == NULL && outputs == NULL);
  const struct data_entries *read_inputs = data_row_view_inputs(NULL);
  const struct data_entries *read_outputs = data_row_view_outputs(NULL);
  failure_count += unit_test_report("NULL", "has no collections to read", read_inputs == NULL && read_outputs == NULL);
  size_t count = dataset_count_rows(NULL);
  failure_count += unit_test_size("the number of rows of NULL", count, 0);
  const struct data_row *row = dataset_row_at(NULL, 0);
  failure_count += unit_test_null("the first row of NULL", row);

  struct data_row *no_row = NULL;
  struct dataset *no_data = NULL;
  data_row_destroy(NULL);
  data_row_destroy(&no_row);
  dataset_destroy(NULL);
  dataset_destroy(&no_data);
  struct data_row *new_row = data_row_create();
  struct dataset *data = dataset_create();
  failure_count += unit_test_report("a row and a dataset", "are created", new_row != NULL && data != NULL);
  data_row_destroy(&new_row);
  dataset_destroy(&data);
  return failure_count + unit_test_report("a row and a dataset", "are NULL after they are destroyed", new_row == NULL && data == NULL);
}

/**
 * Check that rows stand in the order in which they are added.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_order(void) {
  struct dataset *data = notation_make("");
  size_t failure_count = notation_check("a new dataset", data, "");
  dataset_destroy(&data);
  data = notation_make("1>2");
  failure_count += notation_check("one row", data, "1>2");
  dataset_destroy(&data);
  data = notation_make("1 2>3;4>5 6;>;>7;8>");
  failure_count += notation_check("rows with and without inputs and outputs", data, "1 2>3;4>5 6;>;>7;8>");
  const struct data_row *row = dataset_row_at(data, SIZE_MAX);
  failure_count += unit_test_null("the row SIZE_MAX", row);
  dataset_destroy(&data);
  return failure_count;
}

/**
 * Check rows of integers that one call adds.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_added_ints(void) {
  struct dataset *data = dataset_create();
  int inputs[] = {12, 30};
  int outputs[] = {42, -1, 7};
  size_t right_count = (dataset_add_ints(data, inputs, 2, outputs, 3) == DATASET_OK);
  right_count += (dataset_add_ints(data, inputs, 1, NULL, 0) == DATASET_OK);
  right_count += (dataset_add_ints(data, NULL, 0, outputs, 1) == DATASET_OK);
  right_count += (dataset_add_ints(data, NULL, 0, NULL, 0) == DATASET_OK);
  inputs[0] = 99;
  outputs[0] = 99;
  size_t failure_count = unit_test_size("rows of integers that are taken", right_count, 4);
  failure_count += notation_check("rows of integers", data, "12 30>42 -1 7;12>;>42;>");

  right_count = (dataset_add_ints(NULL, inputs, 2, outputs, 1) == DATASET_BAD_ARGUMENT);
  right_count += (dataset_add_ints(data, NULL, 2, outputs, 1) == DATASET_BAD_ARGUMENT);
  right_count += (dataset_add_ints(data, inputs, 2, NULL, 1) == DATASET_BAD_ARGUMENT);
  failure_count += unit_test_size("rows of integers that are refused", right_count, 3);
  failure_count += notation_check("the rows of integers after the refusals", data, "12 30>42 -1 7;12>;>42;>");
  dataset_destroy(&data);
  return failure_count;
}

/**
 * Check rows of texts that one call adds.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_added_texts(void) {
  struct dataset *data = dataset_create();
  char name[] = "ab";
  const char *const inputs[] = {name, ""};
  const char *const outputs[] = {"a longer text than one place has", "c"};
  size_t right_count = (dataset_add_texts(data, inputs, 2, outputs, 2) == DATASET_OK);
  right_count += (dataset_add_texts(data, inputs, 1, NULL, 0) == DATASET_OK);
  right_count += (dataset_add_texts(data, NULL, 0, outputs + 1, 1) == DATASET_OK);
  right_count += (dataset_add_texts(data, NULL, 0, NULL, 0) == DATASET_OK);
  name[0] = 'x';
  size_t failure_count = unit_test_size("rows of texts that are taken", right_count, 4);
  failure_count += notation_check("rows of texts", data, "'ab' ''>'a longer text than one place has' 'c';'ab'>;>'c';>");

  const char *const broken[] = {"d", NULL};
  right_count = (dataset_add_texts(NULL, inputs, 2, outputs, 1) == DATASET_BAD_ARGUMENT);
  right_count += (dataset_add_texts(data, NULL, 2, outputs, 1) == DATASET_BAD_ARGUMENT);
  right_count += (dataset_add_texts(data, inputs, 2, NULL, 1) == DATASET_BAD_ARGUMENT);
  right_count += (dataset_add_texts(data, broken, 2, outputs, 1) == DATASET_BAD_ARGUMENT);
  right_count += (dataset_add_texts(data, inputs, 2, broken, 2) == DATASET_BAD_ARGUMENT);
  failure_count += unit_test_size("rows of texts that are refused", right_count, 5);

  // Nothing of the refused rows is left for the next one.
  enum dataset_status status = dataset_add_texts(data, broken, 1, broken, 1);
  failure_count += unit_test_report("a row of texts after the refusals", "is taken", status == DATASET_OK);
  failure_count += notation_check("the rows of texts after the refusals", data, "'ab' ''>'a longer text than one place has' 'c';'ab'>;>'c';>;'d'>'d'");
  dataset_destroy(&data);
  return failure_count;
}

/**
 * Check rows that dataset_add_row() refuses, and that it takes over and destroys each one.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_rows(void) {
  struct data_row *row = data_row_create();
  enum dataset_status status = dataset_add_row(NULL, &row);
  size_t failure_count = unit_test_report("a row without a dataset", "is refused and destroyed", status == DATASET_BAD_ARGUMENT && row == NULL);
  struct dataset *data = notation_make("1>2");
  status = dataset_add_row(data, NULL);
  failure_count += unit_test_report("no address of a row", "is refused", status == DATASET_BAD_ARGUMENT);
  status = dataset_add_row(data, &row);
  failure_count += unit_test_report("a row that is NULL", "had no memory", status == DATASET_NO_MEMORY);
  failure_count += notation_check("the dataset after three refusals", data, "1>2");
  row = data_row_create();
  status = dataset_add_row(data, &row);
  failure_count += unit_test_report("a row without entries", "is taken, and the pointer is NULL", status == DATASET_OK && row == NULL);
  failure_count += notation_check("the dataset after the next row", data, "1>2;>");
  dataset_destroy(&data);
  return failure_count;
}

/**
 * Check a dataset whose rows are removed one by one, and which gets new ones then.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_removed_rows(void) {
  struct dataset *data = notation_make("1>;2>;3>;4>");
  const struct data_row *last_row = dataset_row_at(data, 3);
  size_t right_count = (dataset_remove_row(data, 1) == DATASET_OK);
  size_t failure_count = notation_check("without a row in the middle", data, "1>;3>;4>");
  right_count += (dataset_remove_row(data, 0) == DATASET_OK);
  failure_count += notation_check("without the first row", data, "3>;4>");
  const struct data_row *moved_row = dataset_row_at(data, 1);
  failure_count += unit_test_report("a row that moves up", "stays the same one", last_row != NULL && moved_row == last_row);
  right_count += (dataset_remove_row(data, 2) == DATASET_BAD_ARGUMENT);
  right_count += (dataset_remove_row(data, SIZE_MAX) == DATASET_BAD_ARGUMENT);
  right_count += (dataset_remove_row(NULL, 0) == DATASET_BAD_ARGUMENT);
  failure_count += notation_check("after places without a row", data, "3>;4>");
  right_count += (dataset_remove_row(data, 1) == DATASET_OK);
  failure_count += notation_check("without the last row", data, "3>");
  right_count += (dataset_remove_row(data, 0) == DATASET_OK);
  failure_count += notation_check("without the only row", data, "");
  right_count += (dataset_remove_row(data, 0) == DATASET_BAD_ARGUMENT);
  failure_count += unit_test_size("right answers of dataset_remove_row()", right_count, 8);
  enum dataset_status status = dataset_add_ints(data, (int[]) {5}, 1, (int[]) {6}, 1);
  failure_count += unit_test_report("a row after the others are gone", "is taken", status == DATASET_OK);
  failure_count += notation_check("with a new row", data, "5>6");
  dataset_destroy(&data);
  return failure_count;
}

/**
 * Check a dataset whose list of rows is full: a row that is removed leaves its place to the next
 * one, which asks for no larger list.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_full_list(void) {
  const struct allocator_counter *counter = allocator_counter_of_program();
  struct dataset *data = dataset_create();
  size_t right_count = 0;
  for (int i = 0; i < FIRST_ROOM; i++) {
    right_count += (dataset_add_ints(data, &i, 1, NULL, 0) == DATASET_OK);
  }
  right_count += (dataset_remove_row(data, 0) == DATASET_OK);
  size_t earlier_count = allocator_counter_calls(counter);
  right_count += (dataset_add_ints(data, (int[]) {FIRST_ROOM}, 1, NULL, 0) == DATASET_OK);
  size_t call_count = allocator_counter_calls(counter) - earlier_count;
  size_t failure_count = unit_test_size("calls for a full list of rows that end well", right_count, FIRST_ROOM + 2);
  failure_count += unit_test_size("blocks of memory for a row at a free place", call_count, 1);
  failure_count += notation_check("a full list after a removal and a new row", data, "1>;2>;3>;4>;5>;6>;7>;8>;9>;10>;11>;12>;13>;14>;15>;16>");
  dataset_destroy(&data);
  return failure_count;
}

/**
 * Check a dataset of many rows, and how often it asks for memory: once for each row, however many
 * values it has, and a few times for the list of the rows.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_many_rows(void) {
  const struct allocator_counter *counter = allocator_counter_of_program();
  int values[LONG_COUNT] = {0};
  struct dataset *data = dataset_create();
  size_t taken_count = 0;
  size_t earlier_count = allocator_counter_calls(counter);
  for (int i = 0; i < MANY_COUNT; i++) {
    values[0] = i;
    values[LONG_COUNT - 1] = -i;
    taken_count += (dataset_add_ints(data, values, LONG_COUNT, values + LONG_COUNT - 1, 1) == DATASET_OK);
  }
  size_t call_count = allocator_counter_calls(counter) - earlier_count;
  size_t failure_count = unit_test_size("rows that are taken", taken_count, MANY_COUNT);
  failure_count += unit_test_report("1,000 rows of 51 integers", "take one block each, and at most 20 more", call_count >= MANY_COUNT && call_count <= MANY_COUNT + 20);

  size_t right_count = 0;
  for (size_t i = 0; i < MANY_COUNT; i++) {
    const struct data_row *row = dataset_row_at(data, i);
    const struct data_entries *inputs = data_row_view_inputs(row);
    const struct data_entries *outputs = data_row_view_outputs(row);
    const struct data_entry *first_entry = data_entries_at(inputs, 0);
    const struct data_entry *output_entry = data_entries_at(outputs, 0);
    const int *first = data_entry_int(first_entry);
    const int *output = data_entry_int(output_entry);
    bool has_values = first != NULL && output != NULL;
    right_count += has_values && *first == (int)i && *output == -(int)i;
  }
  failure_count += unit_test_size("rows that are reached by their number", right_count, MANY_COUNT);
  dataset_destroy(&data);
  return failure_count;
}

/**
 * Check the two calls that give an entry of a row directly.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_entries_of_a_row(void) {
  struct dataset *data = notation_make("1 'a'>7 'b' 9;>");
  const struct data_row *row = dataset_row_at(data, 0);
  const struct data_entry *input = data_row_input_at(row, 1);
  const char *text = data_entry_text(input);
  size_t failure_count = unit_test_text("the second input of a row", text, "a");
  const struct data_entry *output = data_row_output_at(row, 1);
  text = data_entry_text(output);
  failure_count += unit_test_text("the second output of a row", text, "b");

  // The row has two inputs and three outputs.
  input = data_row_input_at(row, 2);
  output = data_row_output_at(row, 3);
  failure_count += unit_test_report("a row", "has nothing behind its last input and its last output", input == NULL && output == NULL);
  input = data_row_input_at(row, SIZE_MAX);
  output = data_row_output_at(row, SIZE_MAX);
  failure_count += unit_test_report("a row", "has nothing at the place SIZE_MAX", input == NULL && output == NULL);
  const struct data_row *empty_row = dataset_row_at(data, 1);
  input = data_row_input_at(empty_row, 0);
  output = data_row_output_at(empty_row, 0);
  failure_count += unit_test_report("a row without entries", "has no first input and no first output", empty_row != NULL && input == NULL && output == NULL);
  input = data_row_input_at(NULL, 0);
  output = data_row_output_at(NULL, 0);
  failure_count += unit_test_report("NULL", "has no first input and no first output", input == NULL && output == NULL);
  dataset_destroy(&data);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_dataset_unit_tests(void) {
  size_t failure_count = check_missing_objects();
  failure_count += check_entries_of_a_row();
  failure_count += check_order();
  failure_count += check_added_ints();
  failure_count += check_added_texts();
  failure_count += check_refused_rows();
  failure_count += check_removed_rows();
  failure_count += check_full_list();
  failure_count += check_many_rows();
  return failure_count;
}
