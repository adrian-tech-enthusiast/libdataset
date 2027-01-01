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
 * @file notation.h
 * @brief A dataset as one line of text: to make one, and to compare one.
 *
 * The notation: "1 2>3;'a'>[010] #" are two rows.
 *
 * - A semicolon stands between two rows, and > between the inputs and the outputs of a row.
 * - A space stands between two entries.
 * - 12 is an integer, and 'a' a text, which has none of the other signs in it.
 * - [010] is a vector of the values 0, 1 and 0, and # is one byte of the test's own.
 */

#ifndef NOTATION_H
#define NOTATION_H

#include <stddef.h>
#include "../include/dataset.h"

/**
 * The room for the text of a dataset: more than any test needs. A text that is cut off is like no
 * right one.
 */
#define NOTATION_SIZE 256

/**
 * Make a dataset.
 *
 * @param const char *notation
 *   Its text.
 *
 * @return struct dataset*
 *   The dataset, which the caller destroys; NULL without memory.
 */
struct dataset* notation_make(const char *notation);

/**
 * Write a dataset as a text. It is "no dataset" for NULL, and ends with "(broken)" when there is a
 * row behind the last one.
 *
 * @param const struct dataset *data
 *   The dataset, or NULL.
 * @param char text_out[NOTATION_SIZE]
 *   Receives the text.
 */
void notation_write(const struct dataset *data, char text_out[NOTATION_SIZE]);

/**
 * Compare a dataset with a text.
 *
 * @param const char *name
 *   Which check it is.
 * @param const struct dataset *data
 *   The dataset, or NULL.
 * @param const char *expected
 *   The text of the dataset that is expected.
 *
 * @return size_t
 *   The number of failures.
 */
size_t notation_check(const char *name, const struct dataset *data, const char *expected);

/**
 * Compare a collection with a text.
 *
 * @param const char *name
 *   Which check it is.
 * @param const struct data_entries *entries
 *   The collection.
 * @param const char *expected
 *   The text of the collection that is expected.
 *
 * @return size_t
 *   The number of failures.
 */
size_t notation_check_entries(const char *name, const struct data_entries *entries, const char *expected);

#endif // NOTATION_H
