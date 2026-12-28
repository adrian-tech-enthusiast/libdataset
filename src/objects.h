/**
 * @file objects.h
 * @brief What is inside the four types of dataset.h, and the functions that only the library's own
 *   files call: their names have _internal_.
 */

#ifndef OBJECTS_H
#define OBJECTS_H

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

  /**
   * Its place in the collection that has it; NULL without one.
   *
   * @var struct data_entry **place.
   */
  struct data_entry **place;
};

/**
 * A number of places for entries.
 */
struct data_entries {

  /**
   * The number of places.
   *
   * @var int size.
   */
  int size;

  /**
   * The places; NULL when there are none. An empty one is NULL.
   *
   * @var struct data_entry **entries.
   */
  struct data_entry **entries;

  /**
   * 1 when a row or an encoding has the collection, and destroys it; otherwise 0.
   *
   * @var int is_owned.
   */
  int is_owned;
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
 * Destroy a collection for its owner, which data_entries_destroy() refuses.
 *
 * @param struct data_entries *entries
 *   The collection; NULL does nothing.
 */
void data_internal_entries_free(struct data_entries *entries);

/**
 * Move every entry of a collection to another one. The places that they had are empty then.
 *
 * @param struct data_entries *target
 *   The collection that gets them.
 * @param int first
 *   The place for the first one. It and the places after it are empty, and there are enough.
 * @param struct data_entries *source
 *   The collection that has them.
 */
void data_internal_entries_move(struct data_entries *target, int first, struct data_entries *source);

/**
 * Create a row over two collections, and take them over.
 *
 * @param struct data_entries *inputs
 *   The inputs, or NULL when they couldn't be created.
 * @param struct data_entries *outputs
 *   The outputs, or NULL.
 *
 * @return struct data_row*
 *   The row. NULL when a collection is NULL or the memory is missing; both are destroyed then.
 */
struct data_row* data_internal_row_create_with(struct data_entries *inputs, struct data_entries *outputs);

/**
 * Take a row out of its dataset, and join the rows beside it.
 *
 * @param struct data_row *row
 *   The row, which a dataset has. Its own fields still name its neighbors afterwards.
 */
void dataset_internal_remove_row(struct data_row *row);

#endif // OBJECTS_H
