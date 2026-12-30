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
 * @file objects.h
 * @brief What is inside the four types of dataset.h, and the functions that only the library's own
 *   files call: their names have _internal_.
 */

#ifndef OBJECTS_H
#define OBJECTS_H

#include <stddef.h>
#include "../include/dataset.h"

/**
 * What an entry holds.
 */
enum data_entry_kind {

  /**
   * An integer.
   */
  DATA_ENTRY_INT,

  /**
   * A text.
   */
  DATA_ENTRY_TEXT,

  /**
   * A vector.
   */
  DATA_ENTRY_VECTOR,

  /**
   * A value of the program's own.
   */
  DATA_ENTRY_OWN,
};

/**
 * One value of a dataset.
 */
struct data_entry {

  /**
   * What the value is.
   *
   * @var enum data_entry_kind kind.
   */
  enum data_entry_kind kind;

  /**
   * The index of its place in the collection that has it; it says nothing without one.
   *
   * @var int index.
   */
  int index;

  /**
   * The collection that has it; NULL without one.
   *
   * @var struct data_entries *collection.
   */
  struct data_entries *collection;

  /**
   * The value, never NULL.
   *
   * @var void *value.
   */
  void *value;

  /**
   * The function that destroys the value, never NULL.
   *
   * @var data_entry_destroy_value_function destroy_value.
   */
  data_entry_destroy_value_function destroy_value;
};

/**
 * A number of places for entries. Each collection belongs to a row, which destroys it.
 */
struct data_entries {

  /**
   * The number of places.
   *
   * @var int size.
   */
  int size;

  /**
   * How many places have room in the array: 0 when there is no array.
   *
   * @var size_t capacity.
   */
  size_t capacity;

  /**
   * The places; NULL when none has room. An empty one is NULL. The array can move when a place is
   * added, so nothing keeps an address in it.
   *
   * @var struct data_entry **entries.
   */
  struct data_entry **entries;
};

/**
 * A row, alone or in a dataset.
 */
struct data_row {

  /**
   * The inputs, never NULL.
   *
   * @var struct data_entries *inputs.
   */
  struct data_entries *inputs;

  /**
   * The outputs, never NULL.
   *
   * @var struct data_entries *outputs.
   */
  struct data_entries *outputs;

  /**
   * The dataset that has the row; NULL without one.
   *
   * @var struct dataset *dataset.
   */
  struct dataset *dataset;

  /**
   * The row before it, or NULL.
   *
   * @var struct data_row *previous.
   */
  struct data_row *previous;

  /**
   * The row after it, or NULL.
   *
   * @var struct data_row *next.
   */
  struct data_row *next;
};

/**
 * The rows, as a list.
 */
struct dataset {

  /**
   * The number of rows.
   *
   * @var int size.
   */
  int size;

  /**
   * The first row, or NULL.
   *
   * @var struct data_row *first.
   */
  struct data_row *first;

  /**
   * The last row, or NULL.
   *
   * @var struct data_row *last.
   */
  struct data_row *last;
};

/**
 * Create an entry that takes a value over.
 *
 * @param enum data_entry_kind kind
 *   What the value is.
 * @param void *value
 *   The value, or NULL when it couldn't be created. It is destroyed when there is no entry.
 * @param data_entry_destroy_value_function destroy_value
 *   The function that destroys it.
 *
 * @return struct data_entry*
 *   The entry. NULL when the value is NULL or the memory is missing.
 */
struct data_entry* data_internal_entry_wrap(enum data_entry_kind kind, void *value, data_entry_destroy_value_function destroy_value);

/**
 * Create a collection whose places are all empty.
 *
 * @param int size
 *   The number of places, 0 or more.
 *
 * @return struct data_entries*
 *   The collection, or NULL without memory.
 */
struct data_entries* data_internal_entries_create(int size);

/**
 * Destroy a collection and its entries.
 *
 * @param struct data_entries *entries
 *   The collection; NULL does nothing.
 */
void data_internal_entries_destroy(struct data_entries *entries);

/**
 * Take a row out of its dataset, and join the rows beside it.
 *
 * @param struct data_row *row
 *   The row, which a dataset has. Its own fields still name its neighbors afterwards.
 */
void dataset_internal_remove_row(struct data_row *row);

#endif // OBJECTS_H
