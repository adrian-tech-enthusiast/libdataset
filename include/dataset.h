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
 * @file dataset.h
 * @brief Hold the examples that a model learns from: rows of inputs with their outputs.
 *
 * A dataset has rows. A row has two collections, its inputs and its outputs, and a collection has
 * entries. An entry holds one value: an integer, a text, a vector, or some bytes of the program.
 *
 * A row of integers or of texts takes one call:
 *
 *   enum dataset_status status = dataset_add_ints(additions, (int[]) {12, 30}, 2, (int[]) {42}, 1);
 *
 * For every other row, a program builds the row and hands it over. One look at the end is enough,
 * because a row remembers the first entry that it could not take:
 *
 *   struct data_row *row = data_row_create();
 *   struct data_entries *inputs = data_row_get_inputs(row);
 *   struct data_entries *outputs = data_row_get_outputs(row);
 *   data_entries_add_vector(inputs, pixels, PIXEL_COUNT);
 *   data_entries_add_int(outputs, digit);
 *   enum dataset_status status = dataset_add_row(images, &row);
 *
 * Three rules hold for all of it:
 *
 *   - An entry has a copy of its value. So everything that the program hands in stays its own, but
 *     for the row that dataset_add_row() takes over.
 *   - A row of a dataset never changes. So what a dataset gives to read is const.
 *   - All memory comes from liballocator, and goes back with dataset_destroy() and
 *     data_row_destroy().
 *
 * Several threads may read and encode the same dataset, as long as none changes it.
 */

#ifndef DATASET_H
#define DATASET_H

#include <stddef.h>
#include <stdio.h>
#include <matrixmath.h>
#include "dataset_status_codes.h"

/**
 * One value, which knows its type.
 */
struct data_entry;

/**
 * A collection of entries: the inputs or the outputs of a row, which it belongs to.
 */
struct data_entries;

/**
 * A row with its inputs and its outputs.
 */
struct data_row;

/**
 * A dataset: rows in the order in which they were added.
 */
struct dataset;

/**
 * Create a dataset without rows.
 *
 * @return struct dataset*
 *   The dataset, for dataset_destroy(), or NULL without memory.
 */
struct dataset* dataset_create(void);

/**
 * Destroy a dataset with its rows.
 *
 * @param struct dataset **data
 *   The program's pointer, which is NULL afterwards. NULL, and a pointer to NULL, do nothing.
 */
void dataset_destroy(struct dataset **data);

/**
 * Add a row of integers to the end of a dataset. A row without inputs or without outputs is right
 * too, also one without both.
 *
 * @param struct dataset *data
 *   The dataset.
 * @param const int *inputs
 *   The inputs of the row. NULL is right for none.
 * @param size_t input_count
 *   How many there are.
 * @param const int *outputs
 *   The outputs of the row. NULL is right for none.
 * @param size_t output_count
 *   How many there are.
 *
 * @return enum dataset_status
 *   DATASET_OK, DATASET_BAD_ARGUMENT for a NULL, or DATASET_NO_MEMORY. After a refusal the dataset
 *   is as it was.
 */
enum dataset_status dataset_add_ints(struct dataset *data, const int *inputs, size_t input_count, const int *outputs, size_t output_count);

/**
 * Add a row of texts to the end of a dataset. A row without inputs or without outputs is right too,
 * also one without both.
 *
 * @param struct dataset *data
 *   The dataset.
 * @param const char *const *inputs
 *   The inputs of the row, which are copied. NULL is right for none.
 * @param size_t input_count
 *   How many there are.
 * @param const char *const *outputs
 *   The outputs of the row, which are copied. NULL is right for none.
 * @param size_t output_count
 *   How many there are.
 *
 * @return enum dataset_status
 *   DATASET_OK, DATASET_BAD_ARGUMENT for a NULL, also in place of one of the texts, or
 *   DATASET_NO_MEMORY. After a refusal the dataset is as it was.
 */
enum dataset_status dataset_add_texts(struct dataset *data, const char *const *inputs, size_t input_count, const char *const *outputs, size_t output_count);

/**
 * Add a row that the program built to the end of a dataset. A row without inputs or without outputs
 * is right too, also one without both.
 *
 * @param struct dataset *data
 *   The dataset.
 * @param struct data_row **row
 *   The program's pointer to the row. The dataset takes the row over, and destroys it when it
 *   refuses it. So the pointer is NULL afterwards in every case.
 *
 * @return enum dataset_status
 *   DATASET_OK. What the row remembers of an entry that it could not take: DATASET_BAD_ARGUMENT or
 *   DATASET_NO_MEMORY. DATASET_BAD_ARGUMENT when data or row is NULL. DATASET_NO_MEMORY without
 *   memory, and for a pointer to NULL, which is what data_row_create() gives then. After a refusal
 *   the dataset is as it was.
 */
enum dataset_status dataset_add_row(struct dataset *data, struct data_row **row);

/**
 * Take a row out of a dataset and destroy it. The rows behind it move up by one.
 *
 * @param struct dataset *data
 *   The dataset.
 * @param size_t index
 *   The place of the row, from 0.
 *
 * @return enum dataset_status
 *   DATASET_OK, or DATASET_BAD_ARGUMENT when data is NULL or has no such row.
 */
enum dataset_status dataset_remove_row(struct dataset *data, size_t index);

/**
 * Tell how many rows a dataset has.
 *
 * @param const struct dataset *data
 *   The dataset.
 *
 * @return size_t
 *   The number of rows; 0 for NULL.
 */
size_t dataset_count_rows(const struct dataset *data);

/**
 * Give the row at a place. It takes the same time for each place.
 *
 * @param const struct dataset *data
 *   The dataset.
 * @param size_t index
 *   The place, from 0.
 *
 * @return const struct data_row*
 *   The row, which stays until it is removed or the dataset is destroyed. NULL when data is NULL or
 *   has no such row.
 */
const struct data_row* dataset_row_at(const struct dataset *data, size_t index);

/**
 * Write a dataset between two lines, with one line for its size and one for each row:
 *
 *   -----------------------------------------------
 *   Dataset: # rows 1.
 *   Row #1: Input [1, 2] - Output [3]
 *   -----------------------------------------------
 *
 * Between the brackets stands what data_entries_write_text() writes.
 *
 * @param const struct dataset *data
 *   The dataset.
 * @param FILE *stream
 *   The stream, such as stdout.
 *
 * @return enum dataset_status
 *   DATASET_OK, DATASET_BAD_ARGUMENT for a NULL, or DATASET_WRITE_FAILED when the stream didn't
 *   take all of it. A stream with a buffer may say so only at fflush() or fclose().
 */
enum dataset_status dataset_write_text(const struct dataset *data, FILE *stream);

/**
 * Create a row without entries.
 *
 * @return struct data_row*
 *   The row, for dataset_add_row() or data_row_destroy(), or NULL without memory. All calls for a
 *   row take the NULL, so a program needs no look at it before dataset_add_row().
 */
struct data_row* data_row_create(void);

/**
 * Destroy a row that no dataset took over.
 *
 * @param struct data_row **row
 *   The program's pointer, which is NULL afterwards. NULL, and a pointer to NULL, do nothing.
 */
void data_row_destroy(struct data_row **row);

/**
 * Give the inputs of a row to add entries to them.
 *
 * @param struct data_row *row
 *   The row.
 *
 * @return struct data_entries*
 *   The collection, which belongs to the row. NULL for NULL.
 */
struct data_entries* data_row_get_inputs(struct data_row *row);

/**
 * Give the outputs of a row to add entries to them.
 *
 * @param struct data_row *row
 *   The row.
 *
 * @return struct data_entries*
 *   The collection, which belongs to the row. NULL for NULL.
 */
struct data_entries* data_row_get_outputs(struct data_row *row);

/**
 * Give the inputs of a row to read them.
 *
 * @param const struct data_row *row
 *   The row.
 *
 * @return const struct data_entries*
 *   The collection, which belongs to the row. NULL for NULL.
 */
const struct data_entries* data_row_view_inputs(const struct data_row *row);

/**
 * Give the outputs of a row to read them.
 *
 * @param const struct data_row *row
 *   The row.
 *
 * @return const struct data_entries*
 *   The collection, which belongs to the row. NULL for NULL.
 */
const struct data_entries* data_row_view_outputs(const struct data_row *row);

/**
 * Give one input of a row to read it, without a call for the collection.
 *
 * @param const struct data_row *row
 *   The row.
 * @param size_t index
 *   The place among the inputs, from 0.
 *
 * @return const struct data_entry*
 *   The entry, which stays as long as data_entries_at() says. NULL when row is NULL or has no such
 *   input; each call that reads an entry takes the NULL.
 */
const struct data_entry* data_row_input_at(const struct data_row *row, size_t index);

/**
 * Give one output of a row to read it, without a call for the collection.
 *
 * @param const struct data_row *row
 *   The row.
 * @param size_t index
 *   The place among the outputs, from 0.
 *
 * @return const struct data_entry*
 *   The entry, as data_row_input_at() gives it. NULL when row is NULL or has no such output.
 */
const struct data_entry* data_row_output_at(const struct data_row *row, size_t index);

/**
 * Add an integer to the end of a collection.
 *
 * Like the three calls below, it gives nothing: a row that could not take an entry remembers the
 * first reason, and takes no more entries. dataset_add_row() refuses the row with this reason, and
 * dataset_encode() does the same with a row that it builds. For a collection that is NULL, nothing
 * happens.
 *
 * @param struct data_entries *entries
 *   The collection.
 * @param int value
 *   The integer.
 */
void data_entries_add_int(struct data_entries *entries, int value);

/**
 * Add a copy of a text to the end of a collection, as data_entries_add_int() says it.
 *
 * @param struct data_entries *entries
 *   The collection.
 * @param const char *text
 *   The text. The row remembers DATASET_BAD_ARGUMENT for NULL, and for a text that stands in this
 *   collection already, because a new entry can move it. A text of the row's other collection is
 *   right.
 */
void data_entries_add_text(struct data_entries *entries, const char *text);

/**
 * Add a vector with a copy of some values to the end of a collection, as data_entries_add_int()
 * says it.
 *
 * @param struct data_entries *entries
 *   The collection.
 * @param const double *values
 *   The values, which may be anything, also NaN for one that is missing. The row remembers
 *   DATASET_BAD_ARGUMENT for NULL, and for values that stand in this collection already, as
 *   data_entries_add_text() says it.
 * @param size_t count
 *   How many there are. The row remembers DATASET_BAD_ARGUMENT for 0.
 */
void data_entries_add_vector(struct data_entries *entries, const double *values, size_t count);

/**
 * Add a copy of some bytes to the end of a collection, as data_entries_add_int() says it. It is for
 * a value of the program's own, such as a struct. The library never looks into it.
 *
 * Only the bytes are copied. What a pointer in them points to stays the program's, which keeps it
 * as long as the dataset needs it, and frees it.
 *
 * @param struct data_entries *entries
 *   The collection.
 * @param const void *bytes
 *   The address of the value. The row remembers DATASET_BAD_ARGUMENT for NULL, and for a value that
 *   stands in this collection already, as data_entries_add_text() says it.
 * @param size_t size
 *   The size of the value, such as sizeof(value). The row remembers DATASET_BAD_ARGUMENT for 0.
 */
void data_entries_add_bytes(struct data_entries *entries, const void *bytes, size_t size);

/**
 * Tell how many entries a collection has.
 *
 * @param const struct data_entries *entries
 *   The collection.
 *
 * @return size_t
 *   The number of entries; 0 for NULL.
 */
size_t data_entries_count(const struct data_entries *entries);

/**
 * Give the entry at a place.
 *
 * @param const struct data_entries *entries
 *   The collection.
 * @param size_t index
 *   The place, from 0.
 *
 * @return const struct data_entry*
 *   The entry. It and its value stay as long as the row. While a row is still built, they stay only
 *   until a call adds the next entry to this collection. NULL when entries is NULL or has no such
 *   place.
 */
const struct data_entry* data_entries_at(const struct data_entries *entries, size_t index);

/**
 * Write the entries of a collection with a comma and a space between them, each as
 * data_entry_write_text() does it.
 *
 * @param const struct data_entries *entries
 *   The collection.
 * @param FILE *stream
 *   The stream.
 *
 * @return enum dataset_status
 *   As dataset_write_text() says.
 */
enum dataset_status data_entries_write_text(const struct data_entries *entries, FILE *stream);

/**
 * Give the integer of an entry.
 *
 * @param const struct data_entry *entry
 *   The entry.
 *
 * @return const int*
 *   The integer. NULL when the entry is NULL or holds something else.
 */
const int* data_entry_int(const struct data_entry *entry);

/**
 * Give the text of an entry.
 *
 * @param const struct data_entry *entry
 *   The entry.
 *
 * @return const char*
 *   The text. NULL when the entry is NULL or holds something else.
 */
const char* data_entry_text(const struct data_entry *entry);

/**
 * Give the vector of an entry, for the functions of libmatrixmath.
 *
 * @param const struct data_entry *entry
 *   The entry.
 *
 * @return const struct vector*
 *   The vector. NULL when the entry is NULL or holds something else.
 */
const struct vector* data_entry_vector(const struct data_entry *entry);

/**
 * Give the bytes of an entry, for a value of the program's own.
 *
 * @param const struct data_entry *entry
 *   The entry.
 * @param size_t size
 *   The size of the value that the program expects, such as sizeof(struct point).
 *
 * @return const void*
 *   The value, at an address that is right for every type. NULL when the entry is NULL, holds
 *   something else, or has another number of bytes.
 */
const void* data_entry_bytes(const struct data_entry *entry, size_t size);

/**
 * Write the value of an entry: an integer as 42, a text as 'abc', a vector as
 * [0.0000000000000, 1.0000000000000], and the program's own bytes as <24 bytes>.
 *
 * A vector has 13 decimals, and its decimal sign is that of the language after setlocale(). Each
 * control character of a text, such as a line break, is written as one space, so a row stays on its
 * line. The rest of the text is written as it is: nothing marks a quote in it, as in 'it's'.
 *
 * @param const struct data_entry *entry
 *   The entry.
 * @param FILE *stream
 *   The stream.
 *
 * @return enum dataset_status
 *   As dataset_write_text() says.
 */
enum dataset_status data_entry_write_text(const struct data_entry *entry, FILE *stream);

#endif // DATASET_H
