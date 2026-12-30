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
 * @brief Build a dataset of rows with inputs and outputs, and encode its values: numbers as texts,
 *   texts as tokens, and tokens as vectors.
 *
 * A dataset holds rows. Each row has two collections, its inputs and its outputs, and a collection
 * has places for entries. An entry holds one value: an integer, a text, a vector, or a value of
 * the program's own.
 *
 * - **Memory:** all of it comes from liballocator. What a function creates goes back with the
 *   destroy function of its type, and never with free().
 * - **Who frees what:** a container owns what was put into it. A function that takes something
 *   over also destroys it when it refuses, so nothing is left to free after a call. But what
 *   another container has already stays there. A vector, or a value of the program's own, goes
 *   into one entry only: the library can't see that two entries have the same one, and it would be
 *   destroyed twice.
 * - **A missing object:** NULL is refused, also where it is the answer of a call that failed. So
 *   several calls can follow each other, and one look at the end is enough:
 *
 *     struct data_entry *seven = data_entry_create_int(7);
 *     int status = data_entries_set(inputs, 0, seven);
 *
 *   A function that makes a new dataset sets errno to EINVAL for the NULL then, and the first
 *   reason is gone. So a program that shows the reason looks after each step. When such a function
 *   gives a dataset, errno stays as it was.
 *
 * - **Printing:** only the functions whose names say so print something, and only the data. What
 *   the output itself refuses shows in ferror(stdout), as after printf().
 * - **What const says:** a const struct dataset * speaks about the list of the rows. A row that a
 *   function gives out of it can still be changed, and so can its collections.
 * - **Threads:** several threads may read the same dataset, also to encode it, as long as none
 *   changes it.
 */

#ifndef DATASET_H
#define DATASET_H

#include <matrixmath.h>

/**
 * One value of a dataset, which knows its kind.
 */
struct data_entry;

/**
 * A collection: a number of places, each with an entry or empty. It is the inputs or the outputs
 * of a row, and belongs to the row.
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
 * Create an entry with an integer.
 *
 * @param int value
 *   The integer.
 *
 * @return struct data_entry*
 *   The entry, or NULL without memory.
 */
struct data_entry* data_entry_create_int(int value);

/**
 * Create an entry with a copy of a text.
 *
 * @param const char *text
 *   The text. It stays the caller's.
 *
 * @return struct data_entry*
 *   The entry. NULL when the text is NULL or the memory is missing.
 */
struct data_entry* data_entry_create_text(const char *text);

/**
 * Create an entry that takes a vector over.
 *
 * @param struct vector *vector
 *   The vector, from libmatrixmath. It belongs to the entry from then on, and is destroyed
 *   also when the call gives NULL.
 *
 * @return struct data_entry*
 *   The entry. NULL when the vector is NULL or has no values, or the memory is missing.
 */
struct data_entry* data_entry_create_vector(struct vector *vector);

/**
 * A function that destroys a value of the program's own, for data_entry_create().
 *
 * @param void *value
 *   The value, never NULL.
 */
typedef void (*data_entry_destroy_value_function)(void *value);

/**
 * Create an entry that takes a value of the program's own over. The library never looks into it:
 * the encoders for integers, texts and tokens refuse the entry, and data_entry_print() too.
 *
 * @param void *value
 *   The value. It belongs to the entry from then on, and is destroyed also when the call gives
 *   NULL.
 * @param data_entry_destroy_value_function destroy_value
 *   The function that destroys the value. NULL stands for allocator_free(), for a value that is
 *   one block of liballocator.
 *
 * @return struct data_entry*
 *   The entry. NULL when the value is NULL or the memory is missing.
 */
struct data_entry* data_entry_create(void *value, data_entry_destroy_value_function destroy_value);

/**
 * Destroy an entry and its value. In a collection, its place is empty then.
 *
 * @param struct data_entry *entry
 *   The entry; NULL does nothing.
 */
void data_entry_destroy(struct data_entry *entry);

/**
 * Give the integer of an entry.
 *
 * @param const struct data_entry *entry
 *   The entry.
 *
 * @return const int*
 *   The integer, which is there as long as the entry. NULL when the entry is NULL or holds
 *   something else.
 */
const int* data_entry_int(const struct data_entry *entry);

/**
 * Give the text of an entry.
 *
 * @param const struct data_entry *entry
 *   The entry.
 *
 * @return const char*
 *   The text, which is there as long as the entry. NULL when the entry is NULL or holds something
 *   else.
 */
const char* data_entry_text(const struct data_entry *entry);

/**
 * Give the vector of an entry. To change its values, set a new entry with another vector.
 *
 * @param const struct data_entry *entry
 *   The entry.
 *
 * @return const struct vector*
 *   The vector, which is there as long as the entry. NULL when the entry is NULL or holds
 *   something else.
 */
const struct vector* data_entry_vector(const struct data_entry *entry);

/**
 * Give the program's own value of an entry. The program may change it, but not destroy it.
 *
 * @param const struct data_entry *entry
 *   The entry.
 *
 * @return void*
 *   The value that data_entry_create() took over, which is there as long as the entry. NULL when
 *   the entry is NULL or holds something else.
 */
void* data_entry_value(const struct data_entry *entry);

/**
 * A function that prints an entry, for data_entries_print() and dataset_print(). It is
 * data_entry_print(), or one of the program's own for its own values.
 *
 * @param const struct data_entry *entry
 *   The entry, never NULL.
 *
 * @return int
 *   0 when it printed the entry, otherwise another number.
 */
typedef int (*data_entry_print_function)(const struct data_entry *entry);

/**
 * Print the value of an entry: an integer as 42, a text as 'abc', and a vector as
 * [0.0000000000000, 1.0000000000000], with 13 decimals. After setlocale(), the decimal sign is
 * that of the language, which may be a comma too. A text is printed as it is: nothing marks a
 * quote in it, as in 'it's'.
 *
 * @param const struct data_entry *entry
 *   The entry.
 *
 * @return int
 *   0 on success. 1 when the entry is NULL or holds a value of the program's own; nothing is
 *   printed then.
 */
int data_entry_print(const struct data_entry *entry);

/**
 * Tell how many places a collection has, the empty ones too.
 *
 * @param const struct data_entries *entries
 *   The collection.
 *
 * @return int
 *   The number of places; 0 for NULL.
 */
int data_entries_size(const struct data_entries *entries);

/**
 * Give the entry at a place. To empty the place, call data_entry_destroy() with the program's own
 * pointer to the entry.
 *
 * @param const struct data_entries *entries
 *   The collection.
 * @param int index
 *   The place, from 0.
 *
 * @return const struct data_entry*
 *   The entry. NULL when the place is empty or there is none with this index.
 */
const struct data_entry* data_entries_get(const struct data_entries *entries, int index);

/**
 * Put an entry at a place. An entry that is there already is destroyed.
 *
 * @param struct data_entries *entries
 *   The collection.
 * @param int index
 *   The place, from 0.
 * @param struct data_entry *entry
 *   The entry. The collection takes it over.
 *
 * @return int
 *   0 on success. 1 when a pointer is NULL, there is no such place, or a collection has the entry
 *   already, also when it is this one. The collection is as it was then. The entry is destroyed,
 *   but for one that a collection has.
 */
int data_entries_set(struct data_entries *entries, int index, struct data_entry *entry);

/**
 * Add a place with an entry to the end of a collection. It is for a function that dataset_encode()
 * calls, and for a row when nobody knows before how many entries it gets.
 *
 * @param struct data_entries *entries
 *   The collection.
 * @param struct data_entry *entry
 *   The entry. The collection takes it over.
 *
 * @return int
 *   0 on success. 1 with the reason in errno: EINVAL when entries is NULL, or a collection has the
 *   entry already, also when it is this one; ERANGE when there are INT_MAX places; and ENOMEM
 *   without memory. An entry that is NULL counts as one that had no memory. The collection is as
 *   it was then. The entry is destroyed, but for one that a collection has.
 */
int data_entries_add(struct data_entries *entries, struct data_entry *entry);

/**
 * Print the entries of a collection, with a comma and a space between them. An empty place leaves
 * nothing, not even its comma. An entry that print_entry refuses leaves its comma: [, 2].
 *
 * @param const struct data_entries *entries
 *   The collection.
 * @param data_entry_print_function print_entry
 *   The function that prints an entry.
 *
 * @return int
 *   0 when every entry was printed. 1 when print_entry refused one; the others are printed. 1 also
 *   when a pointer is NULL, and nothing is printed then.
 */
int data_entries_print(const struct data_entries *entries, data_entry_print_function print_entry);

/**
 * Create a row with its two collections, whose places are all empty.
 *
 * @param int input_count
 *   The number of inputs, 0 or more.
 * @param int output_count
 *   The number of outputs, 0 or more.
 *
 * @return struct data_row*
 *   The row. NULL when a number is negative or the memory is missing.
 */
struct data_row* data_row_create(int input_count, int output_count);

/**
 * Destroy a row with its entries. A row of a dataset is taken out of it first, so ask for the next
 * row before.
 *
 * @param struct data_row *row
 *   The row; NULL does nothing.
 */
void data_row_destroy(struct data_row *row);

/**
 * Give the inputs of a row.
 *
 * @param const struct data_row *row
 *   The row.
 *
 * @return struct data_entries*
 *   The collection, to read and to fill. It belongs to the row. NULL for NULL.
 */
struct data_entries* data_row_inputs(const struct data_row *row);

/**
 * Give the outputs of a row.
 *
 * @param const struct data_row *row
 *   The row.
 *
 * @return struct data_entries*
 *   The collection, to read and to fill. It belongs to the row. NULL for NULL.
 */
struct data_entries* data_row_outputs(const struct data_row *row);

/**
 * Give the row after a row of a dataset.
 *
 * @param const struct data_row *row
 *   The row.
 *
 * @return struct data_row*
 *   The next row. NULL after the last one, for a row without a dataset, and for NULL.
 */
struct data_row* data_row_next(const struct data_row *row);

/**
 * Give the row before a row of a dataset.
 *
 * @param const struct data_row *row
 *   The row.
 *
 * @return struct data_row*
 *   The previous row. NULL before the first one, for a row without a dataset, and for NULL.
 */
struct data_row* data_row_previous(const struct data_row *row);

/**
 * Create a dataset without rows.
 *
 * @return struct dataset*
 *   The dataset, or NULL without memory.
 */
struct dataset* dataset_create(void);

/**
 * Destroy a dataset with its rows.
 *
 * @param struct dataset *data
 *   The dataset; NULL does nothing.
 */
void dataset_destroy(struct dataset *data);

/**
 * Tell how many rows a dataset has.
 *
 * @param const struct dataset *data
 *   The dataset.
 *
 * @return int
 *   The number of rows; 0 for NULL.
 */
int dataset_size(const struct dataset *data);

/**
 * Give the first row of a dataset. data_row_next() leads to the others.
 *
 * @param const struct dataset *data
 *   The dataset.
 *
 * @return struct data_row*
 *   The row, which belongs to the dataset. NULL for a dataset without rows, and for NULL.
 */
struct data_row* dataset_first_row(const struct dataset *data);

/**
 * Give the last row of a dataset. data_row_previous() leads to the others.
 *
 * @param const struct dataset *data
 *   The dataset.
 *
 * @return struct data_row*
 *   The row, which belongs to the dataset. NULL for a dataset without rows, and for NULL.
 */
struct data_row* dataset_last_row(const struct dataset *data);

/**
 * Add a row to the end of a dataset.
 *
 * @param struct dataset *data
 *   The dataset.
 * @param struct data_row *row
 *   The row. The dataset takes it over.
 *
 * @return int
 *   0 on success. 1 when a pointer is NULL, a dataset has the row already, also when it is this
 *   one, or there are INT_MAX rows. The dataset is as it was then. The row is destroyed, but for
 *   one that a dataset has.
 */
int dataset_add_row(struct dataset *data, struct data_row *row);

/**
 * Print a dataset between two lines, with one line for its size and one for each row:
 *
 *   -----------------------------------------------
 *   Dataset: # rows 1.
 *   Row #1: Input [1, 2] - Output [3]
 *   -----------------------------------------------
 *
 * Between the brackets stands what data_entries_print() prints.
 *
 * @param const struct dataset *data
 *   The dataset.
 * @param data_entry_print_function print_entry
 *   The function that prints an entry.
 *
 * @return int
 *   0 when every entry was printed. 1 when print_entry refused one; the others are printed. 1 also
 *   when a pointer is NULL, and nothing is printed then.
 */
int dataset_print(const struct dataset *data, data_entry_print_function print_entry);

/**
 * Make a new dataset with the integers of another one as texts of decimal digits: -12 becomes
 * "-12".
 *
 * @param const struct dataset *numbers
 *   The dataset, whose entries are all integers. It stays as it is.
 *
 * @return struct dataset*
 *   The new dataset, with as many rows, inputs and outputs. NULL with the reason in errno: EINVAL
 *   when numbers is NULL, a place is empty or an entry is no integer, and ENOMEM without memory.
 */
struct dataset* dataset_numbers_to_texts(const struct dataset *numbers);

/**
 * Make a new dataset with the tokens of the texts of another one.
 *
 * A token is the place of a character in the alphabet, from 0. So with "0123456789", the text
 * "42" becomes two entries, the integers 4 and 2, and an empty text becomes none. When a character
 * stands in the alphabet twice, its first place counts.
 *
 * A character is one byte here. A letter with an accent has two or more in UTF-8, and each one is
 * a token of its own.
 *
 * @param const struct dataset *texts
 *   The dataset, whose entries are all texts. It stays as it is.
 * @param const char *alphabet
 *   The characters.
 * @param int alphabet_size
 *   How many there are, at least 1, as strlen() counts them: the byte that ends a text is no
 *   character.
 *
 * @return struct dataset*
 *   The new dataset. NULL with the reason in errno: EINVAL when a pointer is NULL, the alphabet
 *   has fewer characters than alphabet_size says, a place is empty, an entry is no text, or a
 *   character isn't in the alphabet; ERANGE when a row would get more than INT_MAX inputs or
 *   outputs; and ENOMEM without memory.
 */
struct dataset* dataset_texts_to_tokens(const struct dataset *texts, const char *alphabet, int alphabet_size);

/**
 * Make a new dataset with a one-hot vector for each token of another one: 1 at the place of the
 * token, and 0 everywhere else.
 *
 * @param const struct dataset *tokens
 *   The dataset, whose entries are all integers from 0 to alphabet_size - 1. It stays as it is.
 * @param int alphabet_size
 *   The number of characters in the alphabet, at least 1. Each vector has as many values.
 *
 * @return struct dataset*
 *   The new dataset, with as many rows, inputs and outputs. NULL with the reason in errno: EINVAL
 *   when tokens is NULL, alphabet_size is less than 1, a place is empty, or an entry is no integer
 *   or has no place in the alphabet; and ENOMEM without memory.
 */
struct dataset* dataset_tokens_to_vectors(const struct dataset *tokens, int alphabet_size);

/**
 * A function that encodes one entry, for dataset_encode(). It adds the new entries to the row with
 * data_entries_add(): one, several or none.
 *
 * @param const struct data_entry *entry
 *   The entry, which stays in its dataset, or NULL for an empty place.
 * @param struct data_entries *encoded
 *   The inputs or the outputs of the new row, with what the calls before this one have added.
 * @param void *context
 *   What dataset_encode() got for the function.
 *
 * @return int
 *   0 on success. Another number when the entry can't be encoded, with the reason in errno, where
 *   data_entries_add() leaves its own.
 */
typedef int (*data_entry_encode_function)(const struct data_entry *entry, struct data_entries *encoded, void *context);

/**
 * Make a new dataset out of another one with a function of the program's own, which encodes one
 * entry. Its rows are in the same order.
 *
 * @param const struct dataset *raw_dataset
 *   The dataset. It stays as it is.
 * @param data_entry_encode_function encode_entry
 *   The function. It is called for each place of each row, the inputs first.
 * @param void *context
 *   What the function gets with each call, such as its settings, or NULL. The library never looks
 *   into it.
 *
 * @return struct dataset*
 *   The new dataset. NULL with the reason in errno, at the first entry that fails: what
 *   encode_entry left there, or EINVAL when it left nothing. EINVAL also when raw_dataset or
 *   encode_entry is NULL, and ENOMEM without memory.
 */
struct dataset* dataset_encode(const struct dataset *raw_dataset, data_entry_encode_function encode_entry, void *context);

#endif // DATASET_H
