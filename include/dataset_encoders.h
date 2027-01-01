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
 * @file dataset_encoders.h
 * @brief Turn the values of a dataset into what a model takes: numbers into texts, texts into
 *   tokens, and tokens into vectors. And one text into a matrix, and back.
 *
 * Each step makes a new dataset with the same rows in the same order, and leaves the old one as it
 * is. A step that fails gives NULL in the place for the new dataset, and the next step refuses this
 * NULL. So look at the status of each step: that of the first one has the reason.
 *
 * An alphabet is a text with at least one character, and none of them twice. The place of a
 * character in it, from 0, is the token of this character. A character is one byte here: a letter
 * with an accent has two or more in UTF-8, and each one is a character of its own.
 */

#ifndef DATASET_ENCODERS_H
#define DATASET_ENCODERS_H

#include <stddef.h>
#include <matrixmath.h>
#include "dataset.h"

/**
 * Make a new dataset with the integers of another one as texts of decimal digits: -12 becomes
 * "-12".
 *
 * @param const struct dataset *numbers
 *   The dataset, whose entries are all integers.
 * @param struct dataset **texts_out
 *   Receives the new dataset, for dataset_destroy(), or NULL after a failure.
 *
 * @return enum dataset_status
 *   DATASET_OK, DATASET_BAD_ARGUMENT for a NULL or for an entry that is no integer, or
 *   DATASET_NO_MEMORY.
 */
enum dataset_status dataset_numbers_to_texts(const struct dataset *numbers, struct dataset **texts_out);

/**
 * Make a new dataset with the tokens of the texts of another one. So with "0123456789", the text
 * "42" becomes two entries, the integers 4 and 2, and an empty text becomes none.
 *
 * The new dataset remembers the number of characters of the alphabet as its number of classes.
 *
 * @param const struct dataset *texts
 *   The dataset, whose entries are all texts.
 * @param const char *alphabet
 *   The alphabet.
 * @param struct dataset **tokens_out
 *   Receives the new dataset, for dataset_destroy(), or NULL after a failure.
 *
 * @return enum dataset_status
 *   DATASET_OK, DATASET_BAD_ARGUMENT for a NULL, a wrong alphabet or an entry that is no text,
 *   DATASET_NOT_IN_ALPHABET for an unknown character, or DATASET_NO_MEMORY.
 */
enum dataset_status dataset_texts_to_tokens(const struct dataset *texts, const char *alphabet, struct dataset **tokens_out);

/**
 * Say how many classes the integers of a dataset stand for, as dataset_tokens_to_vectors() needs it
 * for tokens that the program added itself, such as the numbers of ten kinds of pictures.
 *
 * @param struct dataset *tokens
 *   The dataset.
 * @param size_t class_count
 *   The number of classes, at least 1. Each integer has to be from 0 to class_count - 1, which
 *   dataset_tokens_to_vectors() looks at.
 *
 * @return enum dataset_status
 *   DATASET_OK, or DATASET_BAD_ARGUMENT for a NULL and for 0 classes.
 */
enum dataset_status dataset_set_class_count(struct dataset *tokens, size_t class_count);

/**
 * Tell how many classes the integers of a dataset stand for.
 *
 * @param const struct dataset *tokens
 *   The dataset.
 *
 * @return size_t
 *   The number of classes. 0 for a dataset that has no such number, and for NULL.
 */
size_t dataset_count_classes(const struct dataset *tokens);

/**
 * Make a new dataset with a vector for each token of another one: 1 at the place of the token, and
 * 0 everywhere else. Each vector has as many values as the tokens have classes.
 *
 * @param const struct dataset *tokens
 *   The dataset, whose entries are all integers. Its number of classes comes from
 *   dataset_texts_to_tokens() or dataset_set_class_count().
 * @param struct dataset **vectors_out
 *   Receives the new dataset, for dataset_destroy(), or NULL after a failure.
 *
 * @return enum dataset_status
 *   DATASET_OK, DATASET_BAD_ARGUMENT for a NULL, a dataset without a number of classes or an entry
 *   that is no integer, DATASET_NOT_IN_ALPHABET for an integer that is no class, or
 *   DATASET_NO_MEMORY.
 */
enum dataset_status dataset_tokens_to_vectors(const struct dataset *tokens, struct dataset **vectors_out);

/**
 * A function of the program that encodes one entry, for dataset_encode(). It adds the new entries
 * with the calls of dataset.h, such as data_entries_add_int(): one, several or none.
 *
 * @param const struct data_entry *entry
 *   The entry, never NULL.
 * @param struct data_entries *encoded
 *   The inputs or the outputs of the new row, with what the calls before this one have added.
 * @param void *context
 *   What dataset_encode() got for the function.
 *
 * @return enum dataset_status
 *   DATASET_OK, or why the entry can't be encoded: DATASET_BAD_ARGUMENT for one of another type,
 *   and DATASET_CALLBACK_FAILED for a reason of the program's own. An entry that the row could not
 *   take needs no look here, because dataset_encode() finds it.
 */
typedef enum dataset_status (*data_entry_encode_function)(const struct data_entry *entry, struct data_entries *encoded, void *context);

/**
 * Make a new dataset out of another one with a function of the program.
 *
 * @param const struct dataset *raw
 *   The dataset.
 * @param data_entry_encode_function encode_entry
 *   The function. It is called for each entry of each row, the inputs first. The first failure ends
 *   it.
 * @param void *context
 *   What the function gets with each call, such as its settings. It may be NULL.
 * @param struct dataset **encoded_out
 *   Receives the new dataset, for dataset_destroy(), or NULL after a failure.
 *
 * @return enum dataset_status
 *   DATASET_OK, DATASET_BAD_ARGUMENT for a NULL, DATASET_NO_MEMORY, what the function gave, or what
 *   a new row remembers of an entry that it could not take. DATASET_CALLBACK_FAILED also when the
 *   function gave a number that is no status.
 */
enum dataset_status dataset_encode(const struct dataset *raw, data_entry_encode_function encode_entry, void *context, struct dataset **encoded_out);

/**
 * Turn a text into a matrix, as a model for sequences takes it: a row for each character, with 1 at
 * the place of the character in the alphabet, and 0 everywhere else.
 *
 * @param const char *text
 *   The text, with at least one character: there is no matrix without rows.
 * @param const char *alphabet
 *   The alphabet. The matrix has a column for each of its characters.
 * @param struct matrix **vectors_out
 *   Receives the matrix, for matrix_destroy(), or NULL after a failure.
 *
 * @return enum dataset_status
 *   DATASET_OK, DATASET_BAD_ARGUMENT for a NULL, an empty text or a wrong alphabet,
 *   DATASET_NOT_IN_ALPHABET for an unknown character, or DATASET_NO_MEMORY.
 */
enum dataset_status dataset_encode_text(const char *text, const char *alphabet, struct matrix **vectors_out);

/**
 * Turn a matrix back into a text: for each row, the character whose column has the largest value.
 * So it takes what dataset_encode_text() gave, and also the scores that a model gives for each
 * character.
 *
 * Of several equal values, the first one counts. Two scores that are equal only on paper can differ
 * in their last bit, and then the larger one counts.
 *
 * @param const struct matrix *scores
 *   The values, with a column for each character of the alphabet.
 * @param const char *alphabet
 *   The alphabet.
 * @param char **text_out
 *   Receives the text, for allocator_free(), or NULL after a failure.
 *
 * @return enum dataset_status
 *   DATASET_OK, DATASET_BAD_ARGUMENT for a NULL, a matrix without values, a wrong alphabet or
 *   another number of columns, DATASET_NOT_FINITE for a value that is infinite or NaN, or
 *   DATASET_NO_MEMORY.
 */
enum dataset_status dataset_decode_text(const struct matrix *scores, const char *alphabet, char **text_out);

#endif // DATASET_ENCODERS_H
