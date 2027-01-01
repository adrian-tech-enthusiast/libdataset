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
 * @file alphabet.h
 * @brief The characters that have a token.
 */

#ifndef ALPHABET_H
#define ALPHABET_H

#include <limits.h>
#include <stddef.h>
#include "../include/dataset_status_codes.h"

/**
 * The token of a character that isn't in the alphabet.
 */
#define ALPHABET_NO_TOKEN (-1)

/**
 * An alphabet, ready to look a character up.
 */
struct alphabet {

  /**
   * The number of its characters.
   *
   * @var size_t size.
   */
  size_t size;

  /**
   * The token of each byte, or ALPHABET_NO_TOKEN.
   *
   * @var int tokens[UCHAR_MAX + 1].
   */
  int tokens[UCHAR_MAX + 1];
};

/**
 * Read an alphabet.
 *
 * @param const char *text
 *   Its characters, in the order of their tokens, or NULL.
 * @param struct alphabet *alphabet_out
 *   Receives the alphabet.
 *
 * @return enum dataset_status
 *   DATASET_OK. DATASET_BAD_ARGUMENT for NULL, a text without characters, and one that has a
 *   character twice.
 */
enum dataset_status dataset_internal_read_alphabet(const char *text, struct alphabet *alphabet_out);

/**
 * Give the token of a character.
 *
 * @param const struct alphabet *alphabet
 *   The alphabet.
 * @param char character
 *   The character.
 *
 * @return int
 *   The token, or ALPHABET_NO_TOKEN when the character isn't in the alphabet.
 */
int dataset_internal_find_token(const struct alphabet *alphabet, char character);

#endif // ALPHABET_H
