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
 * @brief What is inside an entry, a collection, a row and a dataset, and what the files of src/
 *   share.
 *
 * A row has two forms. While a program builds it, its entries and their values stand in lists,
 * which grow. When a dataset takes the row, it is packed: one block of memory has the row, its
 * entries and all their values, and never changes again.
 */

#ifndef OBJECTS_H
#define OBJECTS_H

#include <stddef.h>
#include <allocator.h>
#include <matrixmath.h>
#include "../include/dataset.h"

/**
 * The type of a value.
 */
enum data_entry_type {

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
   * Bytes of the program.
   */
  DATA_ENTRY_BYTES,
};

/**
 * One value.
 */
struct data_entry {

  /**
   * The type of the value.
   *
   * @var enum data_entry_type type.
   */
  enum data_entry_type type;

  /**
   * The value of an integer, and 0 for every other type.
   *
   * @var int number.
   */
  int number;

  /**
   * The bytes of the value behind the address; 0 for an integer, which has none there.
   *
   * @var size_t size.
   */
  size_t size;

  /**
   * The value of every other type, or NULL for an integer.
   *
   * @var void *address.
   */
  void *address;

  /**
   * The value of a vector once more, as libmatrixmath takes it; without values for every other
   * type.
   *
   * @var struct vector vector.
   */
  struct vector vector;
};

/**
 * What a collection needs while it grows.
 */
struct entry_lists {

  /**
   * The entries, of the type struct data_entry.
   *
   * @var struct allocator_list entries.
   */
  struct allocator_list entries;

  /**
   * The values of the entries that have an address, one behind the other. Each one begins at an
   * address that is right for every type, so an item of this list has as many bytes as that needs.
   *
   * @var struct allocator_list values.
   */
  struct allocator_list values;

  /**
   * Where the row remembers the first entry that it could not take; DATASET_OK while there is none.
   * Both collections of a row have the same one.
   *
   * @var enum dataset_status *status.
   */
  enum dataset_status *status;
};

/**
 * The entries of one side of a row.
 */
struct data_entries {

  /**
   * The entries, or NULL for none.
   *
   * @var struct data_entry *items.
   */
  struct data_entry *items;

  /**
   * How many there are.
   *
   * @var size_t count.
   */
  size_t count;

  /**
   * The lists that the entries stand in while the row is built; NULL for a row of a dataset.
   *
   * @var struct entry_lists *lists.
   */
  struct entry_lists *lists;
};

/**
 * A row.
 */
struct data_row {

  /**
   * The inputs.
   *
   * @var struct data_entries inputs.
   */
  struct data_entries inputs;

  /**
   * The outputs.
   *
   * @var struct data_entries outputs.
   */
  struct data_entries outputs;
};

/**
 * A row that is built, with what it needs for that. It never moves, because its parts have the
 * addresses of each other.
 */
struct built_row {

  /**
   * The row that the program sees. It is the first field, so both have the same address.
   *
   * @var struct data_row row.
   */
  struct data_row row;

  /**
   * The lists of the inputs.
   *
   * @var struct entry_lists input_lists.
   */
  struct entry_lists input_lists;

  /**
   * The lists of the outputs.
   *
   * @var struct entry_lists output_lists.
   */
  struct entry_lists output_lists;

  /**
   * What the row remembers of an entry that it could not take.
   *
   * @var enum dataset_status status.
   */
  enum dataset_status status;
};

/**
 * The rows.
 */
struct dataset {

  /**
   * The addresses of the rows, of the type struct data_row *. After a row is removed, the list has
   * more places than there are rows, and the next rows take them.
   *
   * @var struct allocator_list rows.
   */
  struct allocator_list rows;

  /**
   * The number of rows.
   *
   * @var size_t row_count.
   */
  size_t row_count;

  /**
   * The number of classes that the integers stand for; 0 when nobody said one.
   *
   * @var size_t class_count.
   */
  size_t class_count;

  /**
   * The row that the library builds itself, before it is packed. It keeps its memory for the next
   * one.
   *
   * @var struct built_row draft.
   */
  struct built_row draft;
};

/**
 * Start a collection without entries.
 *
 * @param struct data_entries *entries
 *   The collection.
 * @param struct entry_lists *lists
 *   Its lists, which are started too.
 * @param enum dataset_status *status
 *   Where its row remembers an entry that it could not take.
 */
void data_internal_start_entries(struct data_entries *entries, struct entry_lists *lists, enum dataset_status *status);

/**
 * Take all entries out of a collection that is built, and keep its memory for the next ones.
 *
 * @param struct data_entries *entries
 *   The collection.
 */
void data_internal_clear_entries(struct data_entries *entries);

/**
 * Free the lists of a collection that is built.
 *
 * @param struct data_entries *entries
 *   The collection.
 */
void data_internal_free_entries(struct data_entries *entries);

/**
 * Add a vector to a collection, and give the place of its values to the caller, who writes them.
 *
 * @param struct data_entries *entries
 *   The collection, or NULL.
 * @param size_t count
 *   The number of values, at least 1.
 *
 * @return double*
 *   The place of the values. NULL when the row can't take the entry, which it remembers then.
 */
double* data_internal_add_empty_vector(struct data_entries *entries, size_t count);

/**
 * Tell how many bytes a packed collection needs.
 *
 * @param const struct data_entries *entries
 *   The collection, which is built.
 *
 * @return size_t
 *   The number of bytes. What stands behind them begins at an address that is right for every type.
 *   SIZE_MAX when the number is too large for a size_t.
 */
size_t data_internal_measure_entries(const struct data_entries *entries);

/**
 * Pack a collection: copy its entries, and their values behind them.
 *
 * @param const struct data_entries *entries
 *   The collection, which is built.
 * @param unsigned char *place
 *   The place for it, which has as many bytes as data_internal_measure_entries() says, at an
 *   address that is right for every type.
 *
 * @return struct data_entries
 *   The packed collection.
 */
struct data_entries data_internal_pack_entries(const struct data_entries *entries, unsigned char *place);

/**
 * Start a row without entries.
 *
 * @param struct built_row *built
 *   The row.
 */
void data_internal_start_row(struct built_row *built);

/**
 * Take all entries out of a row that is built, also what it remembers, and keep its memory for the
 * next ones.
 *
 * @param struct built_row *built
 *   The row.
 */
void data_internal_clear_row(struct built_row *built);

/**
 * Free the lists of a row that is built.
 *
 * @param struct data_row *row
 *   The row.
 */
void data_internal_free_row_lists(struct data_row *row);

/**
 * Pack a row into one block of memory.
 *
 * @param const struct data_row *row
 *   The row, which is built. It stays as it is.
 * @param struct data_row **packed_out
 *   Receives the packed row, for allocator_free(), or NULL after a refusal.
 *
 * @return enum dataset_status
 *   DATASET_OK, what the row remembers of an entry that it could not take, or DATASET_NO_MEMORY.
 */
enum dataset_status data_internal_pack_row(const struct data_row *row, struct data_row **packed_out);

/**
 * Pack the draft of a dataset, and add it as its last row. The draft is empty afterwards, also
 * after a refusal.
 *
 * @param struct dataset *data
 *   The dataset.
 *
 * @return enum dataset_status
 *   DATASET_OK, what the draft remembers of an entry that it could not take, or DATASET_NO_MEMORY.
 *   After a refusal the dataset has the rows that it had.
 */
enum dataset_status dataset_internal_add_draft(struct dataset *data);

#endif // OBJECTS_H
