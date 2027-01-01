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
 * @brief The tests of a collection: its places, how it grows, and what its row remembers.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <matrixmath.h>
#include <test.h>
#include "../include/dataset.h"
#include "entries_unit_tests.h"
#include "notation.h"

/**
 * The room for a text of a test.
 */
#define TEXT_SIZE 64

/**
 * The entries of a collection that grows: enough for several larger blocks, both for the entries
 * and for their values. It is odd, so the entries of a packed row don't end at an address that is
 * right for every type.
 */
#define MANY_COUNT 401

/**
 * Check what the calls for a collection do with NULL, and with places that aren't there.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_places(void) {
  data_entries_add_int(NULL, 1);
  data_entries_add_text(NULL, "a");
  data_entries_add_vector(NULL, (double[]) {1.0}, 1);
  data_entries_add_bytes(NULL, "a", 1);
  size_t count = data_entries_count(NULL);
  size_t failure_count = unit_test_size("NULL has no entries", count, 0);
  const struct data_entry *entry = data_entries_at(NULL, 0);
  failure_count += unit_test_null("NULL has no first entry", entry);

  struct data_row *row = data_row_create();
  struct data_entries *inputs = data_row_get_inputs(row);
  entry = data_entries_at(inputs, 0);
  failure_count += unit_test_null("a new collection has no first entry", entry);
  data_entries_add_int(inputs, 5);
  data_entries_add_text(inputs, "b");
  data_entries_add_vector(inputs, (double[]) {1.0, 2.0}, 2);
  data_entries_add_bytes(inputs, "#", 1);
  failure_count += notation_check_entries("an entry of each type", inputs, "5 'b' [12] #");
  entry = data_entries_at(inputs, 4);
  failure_count += unit_test_null("the place behind the last entry", entry);
  entry = data_entries_at(inputs, SIZE_MAX);
  failure_count += unit_test_null("the place SIZE_MAX", entry);
  const struct data_entries *outputs = data_row_view_outputs(row);
  failure_count += notation_check_entries("the other collection of the row", outputs, "");
  data_row_destroy(&row);
  return failure_count;
}

/**
 * Write the text that stands at a place of the collection that grows.
 *
 * @param size_t index
 *   The place.
 * @param char text_out[TEXT_SIZE]
 *   Receives the text, which is longer at each place than at the one before, up to 40 characters.
 */
static void write_text_of(size_t index, char text_out[TEXT_SIZE]) {
  int width = (int)(index % 40);
  (void)snprintf(text_out, TEXT_SIZE, "%*zu", width, index); // At most 40 characters.
}

/**
 * Add the next entry to the collection that grows: an integer, a text, a vector and bytes in turn.
 *
 * @param struct data_entries *entries
 *   The collection.
 * @param size_t index
 *   The place of the entry.
 */
static void add_next(struct data_entries *entries, size_t index) {
  if (index % 4 == 0) {
    data_entries_add_int(entries, (int)index);
  } else if (index % 4 == 1) {
    char text[TEXT_SIZE];
    write_text_of(index, text);
    data_entries_add_text(entries, text);
  } else if (index % 4 == 2) {
    const double values[] = {(double)index, 0.1, (double)index / 3.0};
    data_entries_add_vector(entries, values, 1 + index % 3);
  } else {
    data_entries_add_bytes(entries, &index, sizeof(index));
  }
}

/**
 * Tell whether an address is right for every type.
 *
 * @param const void *address
 *   The address.
 *
 * @return bool
 *   true when it is, otherwise false.
 */
static bool is_aligned(const void *address) {
  return (uintptr_t)address % _Alignof(max_align_t) == 0;
}

/**
 * Tell whether an entry is the one that add_next() added at its place.
 *
 * @param const struct data_entry *entry
 *   The entry.
 * @param size_t index
 *   The place.
 *
 * @return bool
 *   true when it is, otherwise false.
 */
static bool is_right_entry(const struct data_entry *entry, size_t index) {
  const int *number = data_entry_int(entry);
  const char *text = data_entry_text(entry);
  const struct vector *vector = data_entry_vector(entry);
  const size_t *bytes = data_entry_bytes(entry, sizeof(index));
  if (index % 4 == 0) {
    return number != NULL && *number == (int)index;
  }
  if (index % 4 == 1) {
    char expected_text[TEXT_SIZE];
    write_text_of(index, expected_text);
    return text != NULL && strcmp(text, expected_text) == 0;
  }
  if (index % 4 == 2) {
    const double expected[] = {(double)index, 0.1, (double)index / 3.0};
    size_t count = 1 + index % 3;
    bool has_values = vector != NULL && vector->count == count && is_aligned(vector->items);
    return has_values && unit_test_are_same_numbers(vector->items, expected, count);
  }
  return bytes != NULL && *bytes == index && is_aligned(bytes);
}

/**
 * Count the entries of a collection that are the ones that add_next() added.
 *
 * @param const struct data_entries *entries
 *   The collection.
 * @param size_t first_index
 *   What add_next() got for its first entry.
 *
 * @return size_t
 *   The number of right entries.
 */
static size_t count_right(const struct data_entries *entries, size_t first_index) {
  size_t count = data_entries_count(entries);
  size_t right_count = 0;
  for (size_t i = 0; i < count; i++) {
    const struct data_entry *entry = data_entries_at(entries, i);
    right_count += is_right_entry(entry, first_index + i);
  }
  return right_count;
}

/**
 * Check a row whose collections grow: each value stays right when the others move, and when the
 * dataset packs the row.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_growth(void) {
  struct dataset *data = dataset_create();
  struct data_row *row = data_row_create();
  struct data_entries *inputs = data_row_get_inputs(row);
  struct data_entries *outputs = data_row_get_outputs(row);
  size_t wrong_count = 0;
  for (size_t i = 0; i < MANY_COUNT; i++) {
    add_next(inputs, i);
    add_next(outputs, i + 1);
    wrong_count += (count_right(inputs, 0) != i + 1);
    wrong_count += (count_right(outputs, 1) != i + 1);
  }
  size_t failure_count = unit_test_size("steps after which an entry of a growing row is wrong", wrong_count, 0);
  enum dataset_status status = dataset_add_row(data, &row);
  failure_count += unit_test_report("dataset_add_row()", "takes the row that has grown", status == DATASET_OK);
  const struct data_row *packed = dataset_row_at(data, 0);
  const struct data_entries *packed_inputs = data_row_view_inputs(packed);
  const struct data_entries *packed_outputs = data_row_view_outputs(packed);
  size_t right_count = count_right(packed_inputs, 0);
  failure_count += unit_test_size("the right inputs of the row in the dataset", right_count, MANY_COUNT);
  right_count = count_right(packed_outputs, 1);
  failure_count += unit_test_size("the right outputs of the row in the dataset", right_count, MANY_COUNT);
  dataset_destroy(&data);
  return failure_count;
}

/**
 * The wrong additions.
 */
enum wrong_addition {

  /**
   * A text that is NULL.
   */
  NO_TEXT,

  /**
   * A vector whose values are NULL.
   */
  NO_VALUES,

  /**
   * A vector of 0 values.
   */
  EMPTY_VECTOR,

  /**
   * Bytes that are NULL.
   */
  NO_BYTES,

  /**
   * 0 bytes.
   */
  EMPTY_BYTES,

  /**
   * A vector that is larger than any memory.
   */
  HUGE_VECTOR,

  /**
   * As many bytes as a size_t counts.
   */
  HUGE_BYTES,
};

/**
 * A wrong addition, and what its row remembers.
 */
struct refusal_case {

  /**
   * What is wrong, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The addition.
   *
   * @var enum wrong_addition addition.
   */
  enum wrong_addition addition;

  /**
   * What the row remembers.
   *
   * @var enum dataset_status expected.
   */
  enum dataset_status expected;
};

/**
 * Make a wrong addition.
 *
 * @param struct data_entries *entries
 *   The collection.
 * @param enum wrong_addition addition
 *   The addition.
 */
static void add_wrong(struct data_entries *entries, enum wrong_addition addition) {
  static const double value = 1.0;
  if (addition == NO_TEXT) {
    data_entries_add_text(entries, NULL);
  } else if (addition == NO_VALUES) {
    data_entries_add_vector(entries, NULL, 1);
  } else if (addition == EMPTY_VECTOR) {
    data_entries_add_vector(entries, &value, 0);
  } else if (addition == NO_BYTES) {
    data_entries_add_bytes(entries, NULL, 1);
  } else if (addition == EMPTY_BYTES) {
    data_entries_add_bytes(entries, &value, 0);
  } else if (addition == HUGE_VECTOR) {
    // In bytes, this count would be 8 when nobody looks at the overflow.
    data_entries_add_vector(entries, &value, SIZE_MAX / sizeof(double) + 2);
  } else {
    data_entries_add_bytes(entries, &value, SIZE_MAX);
  }
}

/**
 * Check that a row remembers its first wrong addition, takes nothing more, and is refused with this
 * reason.
 *
 * @param const struct refusal_case *test
 *   The case.
 * @param bool is_output
 *   true for a wrong output, and false for a wrong input.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refusal(const struct refusal_case *test, bool is_output) {
  char name[TEXT_SIZE];
  (void)snprintf(name, sizeof(name), "%s as an %s", test->name, is_output ? "output" : "input"); // Each name fits.
  unit_test_begin_case(name);
  struct dataset *data = notation_make("1>2");
  struct data_row *row = data_row_create();
  struct data_entries *inputs = data_row_get_inputs(row);
  struct data_entries *outputs = data_row_get_outputs(row);
  data_entries_add_int(inputs, 7);
  data_entries_add_text(outputs, "before");
  add_wrong(is_output ? outputs : inputs, test->addition);

  // None of these is taken, and none of the two wrong ones is the first.
  data_entries_add_int(inputs, 8);
  data_entries_add_text(outputs, "after");
  data_entries_add_vector(inputs, (double[]) {1.0}, 1);
  data_entries_add_bytes(outputs, "#", 1);
  add_wrong(inputs, NO_TEXT);
  add_wrong(outputs, HUGE_VECTOR);
  size_t failure_count = notation_check_entries("the inputs", inputs, "7");
  failure_count += notation_check_entries("the outputs", outputs, "'before'");
  enum dataset_status status = dataset_add_row(data, &row);
  failure_count += unit_test_report("dataset_add_row()", "gives the first reason", status == test->expected);
  failure_count += unit_test_null("the row", row);
  failure_count += notation_check("the dataset", data, "1>2");
  dataset_destroy(&data);
  unit_test_end_case();
  return failure_count;
}

/**
 * Check every wrong addition on both sides of a row.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refusals(void) {
  static const struct refusal_case cases[] = {
    {"no text", NO_TEXT, DATASET_BAD_ARGUMENT},
    {"a vector without an array", NO_VALUES, DATASET_BAD_ARGUMENT},
    {"a vector of 0 values", EMPTY_VECTOR, DATASET_BAD_ARGUMENT},
    {"bytes without an address", NO_BYTES, DATASET_BAD_ARGUMENT},
    {"0 bytes", EMPTY_BYTES, DATASET_BAD_ARGUMENT},
    {"a vector above SIZE_MAX bytes", HUGE_VECTOR, DATASET_NO_MEMORY},
    {"SIZE_MAX bytes", HUGE_BYTES, DATASET_NO_MEMORY},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_refusal(&cases[i], false);
    failure_count += check_refusal(&cases[i], true);
  }
  return failure_count;
}

/**
 * A value that stands in a collection.
 */
struct standing_case {

  /**
   * What the value is.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Adds the value of one collection to another one.
   *
   * @var void (*add)(struct data_entries *target, const struct data_entries *source).
   */
  void (*add)(struct data_entries *target, const struct data_entries *source);

  /**
   * The other collection of the row with this value at its end.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * Add the text of a collection to another one.
 *
 * @param struct data_entries *target
 *   The collection that gets it.
 * @param const struct data_entries *source
 *   The collection that has it at the place 0.
 */
static void add_standing_text(struct data_entries *target, const struct data_entries *source) {
  const struct data_entry *entry = data_entries_at(source, 0);
  const char *text = data_entry_text(entry);
  data_entries_add_text(target, text);
}

/**
 * Add the end of the text of a collection to another one.
 *
 * @param struct data_entries *target
 *   The collection that gets it.
 * @param const struct data_entries *source
 *   The collection that has the text "ab" at the place 0.
 */
static void add_standing_end(struct data_entries *target, const struct data_entries *source) {
  const struct data_entry *entry = data_entries_at(source, 0);
  const char *text = data_entry_text(entry);
  data_entries_add_text(target, &text[1]);
}

/**
 * Add the vector of a collection to another one.
 *
 * @param struct data_entries *target
 *   The collection that gets it.
 * @param const struct data_entries *source
 *   The collection that has it at the place 1.
 */
static void add_standing_vector(struct data_entries *target, const struct data_entries *source) {
  const struct data_entry *entry = data_entries_at(source, 1);
  const struct vector *vector = data_entry_vector(entry);
  data_entries_add_vector(target, vector->items, vector->count);
}

/**
 * Add the byte of a collection to another one.
 *
 * @param struct data_entries *target
 *   The collection that gets it.
 * @param const struct data_entries *source
 *   The collection that has it at the place 2.
 */
static void add_standing_byte(struct data_entries *target, const struct data_entries *source) {
  const struct data_entry *entry = data_entries_at(source, 2);
  const void *byte = data_entry_bytes(entry, 1);
  data_entries_add_bytes(target, byte, 1);
}

/**
 * Check a value that stands in a collection: this collection refuses it, and the other one of the
 * row takes it.
 *
 * @param const struct standing_case *test
 *   The case.
 * @param bool is_same
 *   true to add it to the collection that has it.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_standing_value(const struct standing_case *test, bool is_same) {
  char name[TEXT_SIZE];
  (void)snprintf(name, sizeof(name), "%s of the %s collection", test->name, is_same ? "same" : "other"); // Each name fits.
  unit_test_begin_case(name);
  struct dataset *data = dataset_create();
  struct data_row *row = data_row_create();
  struct data_entries *inputs = data_row_get_inputs(row);
  struct data_entries *outputs = data_row_get_outputs(row);
  data_entries_add_text(inputs, "ab");
  data_entries_add_vector(inputs, (double[]) {1.0, 2.0}, 2);
  data_entries_add_bytes(inputs, "#", 1);
  data_entries_add_int(outputs, 7);
  test->add(is_same ? inputs : outputs, inputs);
  size_t failure_count = notation_check_entries("the inputs", inputs, "'ab' [12] #");
  failure_count += notation_check_entries("the outputs", outputs, is_same ? "7" : test->expected);
  enum dataset_status status = dataset_add_row(data, &row);
  failure_count += unit_test_report("dataset_add_row()", "gives the right status", status == (is_same ? DATASET_BAD_ARGUMENT : DATASET_OK));
  dataset_destroy(&data);
  unit_test_end_case();
  return failure_count;
}

/**
 * Check the values that stand in a collection, and the memory of its entries.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_standing_values(void) {
  static const struct standing_case cases[] = {
    {"the text", add_standing_text, "7 'ab'"},
    {"the end of the text", add_standing_end, "7 'b'"},
    {"the vector", add_standing_vector, "7 [12]"},
    {"the byte", add_standing_byte, "7 #"},
  };
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(cases) / sizeof(cases[0]); i++) {
    failure_count += check_standing_value(&cases[i], true);
    failure_count += check_standing_value(&cases[i], false);
  }
  struct dataset *data = dataset_create();
  struct data_row *row = data_row_create();
  struct data_entries *inputs = data_row_get_inputs(row);
  data_entries_add_int(inputs, 7);
  const struct data_entry *entry = data_entries_at(inputs, 0);
  data_entries_add_bytes(inputs, entry, 1);
  enum dataset_status status = dataset_add_row(data, &row);
  failure_count += unit_test_report("a byte of an entry itself", "is refused by its collection", status == DATASET_BAD_ARGUMENT);
  dataset_destroy(&data);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_entries_unit_tests(void) {
  size_t failure_count = check_places();
  failure_count += check_growth();
  failure_count += check_refusals();
  failure_count += check_standing_values();
  return failure_count;
}
