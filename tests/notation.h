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
 * "12 -7>'ab';_>" is a dataset with two rows. The first one has the integers 12 and -7 as inputs,
 * and the text ab as its output. The second one has an empty place as its input, and no outputs.
 *
 * - A ; stands between two rows, a > between the inputs and the outputs, and a space between two
 *   entries.
 * - [010] is a vector of the values 0, 1 and 0, and # a value of the test's own.
 */

#ifndef NOTATION_H
#define NOTATION_H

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
 * Write a dataset as a text. It is "no dataset" for NULL, and ends with "(broken)" when the number
 * of rows or the links between them are wrong.
 *
 * @param const struct dataset *data
 *   The dataset, or NULL.
 * @param char *text
 *   Receives the text; NOTATION_SIZE bytes fit.
 */
void notation_write(const struct dataset *data, char *text);

/**
 * Write a collection as a text.
 *
 * @param const struct data_entries *entries
 *   The collection.
 * @param char *text
 *   Receives the text; NOTATION_SIZE bytes fit.
 */
void notation_write_entries(const struct data_entries *entries, char *text);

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
 * @return int
 *   The number of checks that failed: 0 or 1.
 */
int notation_check(const char *name, const struct dataset *data, const char *expected);

#endif // NOTATION_H
