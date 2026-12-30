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
 * @file print_main.c
 * @brief Print entries, collections and datasets. The build compares the output with
 *   tests/expected/print.txt.
 *
 * What can't be created is missing in the output, so the comparison fails.
 */

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <allocator.h>
#include <matrixmath.h>
#include "../include/dataset.h"

/**
 * End the line of a case with the status.
 *
 * @param int status
 *   What the print function gave.
 */
static void print_status(int status) {
  printf(" status %d\n", status);
}

/**
 * Print an entry, and destroy it.
 *
 * @param const char *name
 *   What it shows.
 * @param struct data_entry *entry
 *   The entry, or NULL.
 */
static void print_entry(const char *name, struct data_entry *entry) {
  printf("%s: ", name);
  int status = data_entry_print(entry);
  print_status(status);
  data_entry_destroy(entry);
}

/**
 * Create an entry with three values that show the decimals.
 *
 * @return struct data_entry*
 *   The entry, or NULL without memory.
 */
static struct data_entry* create_vector_entry(void) {
  struct vector *vector = vector_create(3);
  if (vector == NULL) {
    return NULL;
  }
  vector->items[0] = 1;
  vector->items[1] = -2.5;
  vector->items[2] = 1.0 / 3;
  return data_entry_create_vector(vector);
}

/**
 * Print an entry of each kind.
 */
static void print_entries(void) {
  printf("=== data_entry_print ===\n");
  struct data_entry *entry = data_entry_create_int(42);
  print_entry("an integer", entry);
  entry = data_entry_create_int(INT_MIN);
  print_entry("the smallest integer", entry);
  entry = data_entry_create_text("12 + 34");
  print_entry("a text", entry);
  entry = data_entry_create_text("");
  print_entry("an empty text", entry);
  entry = create_vector_entry();
  print_entry("a vector", entry);
  struct vector *vector = vector_create(1);
  entry = data_entry_create_vector(vector);
  print_entry("a vector of one value", entry);
  print_entry("NULL", NULL);
}

/**
 * Print an entry in the test's own way: an integer between two stars, and nothing else.
 *
 * @param const struct data_entry *entry
 *   The entry.
 *
 * @return int
 *   0 on success; 1 when it is no integer.
 */
static int print_with_stars(const struct data_entry *entry) {
  const int *number = data_entry_int(entry);
  if (number == NULL) {
    return 1;
  }
  printf("*%d*", *number);
  return 0;
}

/**
 * Create a value of the test's own, which data_entry_print() refuses.
 *
 * @return struct data_entry*
 *   The entry, or NULL without memory.
 */
static struct data_entry* create_own_entry(void) {
  void *block = allocator_allocate(1, 1);
  return data_entry_create(block, NULL);
}

/**
 * Print a collection of three places, and destroy it.
 *
 * @param const char *name
 *   What it shows.
 * @param struct data_entry *const *places
 *   Three entries, which the collection takes over. NULL leaves a place empty.
 * @param data_entry_print_function print_one
 *   The function that prints an entry, or NULL.
 */
static void print_places(const char *name, struct data_entry *const *places, data_entry_print_function print_one) {
  struct data_row *row = data_row_create(3, 0);
  struct data_entries *entries = data_row_inputs(row);
  int set_count = 0;
  for (int i = 0; i < 3; i++) {
    set_count += (data_entries_set(entries, i, places[i]) == 0);
  }
  printf("%s, %d entries: ", name, set_count);
  int status = data_entries_print(entries, print_one);
  print_status(status);
  data_row_destroy(row);
}

/**
 * Print collections.
 */
static void print_collections(void) {
  printf("=== data_entries_print ===\n");
  struct data_entry *kinds[3] = {data_entry_create_int(7), data_entry_create_text("seven"), create_vector_entry()};
  print_places("each kind", kinds, data_entry_print);
  struct data_entry *middle[3] = {NULL, data_entry_create_int(3), NULL};
  print_places("empty places at the ends", middle, data_entry_print);
  struct data_entry *ends[3] = {data_entry_create_int(1), NULL, data_entry_create_int(3)};
  print_places("an empty place in the middle", ends, data_entry_print);
  struct data_entry *own[3] = {create_own_entry(), data_entry_create_int(3), create_own_entry()};
  print_places("values that can't be printed", own, data_entry_print);
  struct data_entry *starred[3] = {data_entry_create_int(1), data_entry_create_text("2"), data_entry_create_int(3)};
  print_places("a function of the test's own", starred, print_with_stars);
  struct data_entry *unprinted[3] = {data_entry_create_int(1), NULL, NULL};
  print_places("no function", unprinted, NULL);
  struct data_row *empty_row = data_row_create(0, 0);
  const struct data_entries *empty = data_row_inputs(empty_row);
  printf("a collection without places: ");
  int status = data_entries_print(empty, data_entry_print);
  print_status(status);
  data_row_destroy(empty_row);
  printf("NULL: ");
  status = data_entries_print(NULL, data_entry_print);
  print_status(status);
}

/**
 * Add a row with two inputs and one output to a dataset.
 *
 * @param struct dataset *data
 *   The dataset.
 * @param struct data_entry *first
 *   The first input, or NULL for an empty place. The row takes all three over.
 * @param struct data_entry *second
 *   The second input, or NULL.
 * @param struct data_entry *output
 *   The output, or NULL.
 */
static void add_row(struct dataset *data, struct data_entry *first, struct data_entry *second, struct data_entry *output) {
  struct data_row *row = data_row_create(2, 1);
  struct data_entries *inputs = data_row_inputs(row);
  struct data_entries *outputs = data_row_outputs(row);

  // The output shows what isn't set or added.
  (void)data_entries_set(inputs, 0, first);
  (void)data_entries_set(inputs, 1, second);
  (void)data_entries_set(outputs, 0, output);
  (void)dataset_add_row(data, row);
}

/**
 * Add a row of integers to a dataset.
 *
 * @param struct dataset *data
 *   The dataset.
 * @param int first
 *   The first input; the second one is larger by 1, and the output is their sum.
 */
static void add_sum(struct dataset *data, int first) {
  struct data_entry *first_input = data_entry_create_int(first);
  struct data_entry *second_input = data_entry_create_int(first + 1);
  struct data_entry *sum = data_entry_create_int(2 * first + 1);
  add_row(data, first_input, second_input, sum);
}

/**
 * Print a dataset, and destroy it.
 *
 * @param const char *name
 *   What it shows.
 * @param struct dataset *data
 *   The dataset, or NULL.
 * @param data_entry_print_function print_one
 *   The function that prints an entry, or NULL.
 */
static void print_dataset(const char *name, struct dataset *data, data_entry_print_function print_one) {
  printf("%s:\n", name);
  int status = dataset_print(data, print_one);
  print_status(status);
  dataset_destroy(data);
}

/**
 * Print datasets.
 */
static void print_datasets(void) {
  printf("=== dataset_print ===\n");
  struct dataset *data = dataset_create();
  add_sum(data, 1);
  add_sum(data, 4);
  struct data_row *empty_row = data_row_create(0, 0);
  (void)dataset_add_row(data, empty_row); // The output shows it.
  print_dataset("three rows, the last one without inputs and outputs", data, data_entry_print);

  data = dataset_create();
  struct data_entry *own_input = create_own_entry();
  struct data_entry *number = data_entry_create_int(2);
  add_row(data, own_input, number, NULL);
  add_sum(data, 4);
  print_dataset("an input that can't be printed", data, data_entry_print);

  data = dataset_create();
  struct data_entry *own_output = create_own_entry();
  number = data_entry_create_int(2);
  add_row(data, NULL, number, own_output);
  add_sum(data, 4);
  print_dataset("an output that can't be printed", data, data_entry_print);

  data = dataset_create();
  add_sum(data, 1);
  print_dataset("a function of the test's own", data, print_with_stars);
  data = dataset_create();
  print_dataset("no rows", data, data_entry_print);
  data = dataset_create();
  print_dataset("no function", data, NULL);
  print_dataset("NULL", NULL, data_entry_print);
}

/**
 * Print everything.
 *
 * @return int
 *   EXIT_SUCCESS: the output says what is wrong.
 */
int main(void) {
  print_entries();
  print_collections();
  print_datasets();
  return EXIT_SUCCESS;
}
