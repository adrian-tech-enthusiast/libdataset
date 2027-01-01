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
 * @file alphabet.c
 * @brief The characters that have a token.
 */

#include <limits.h>
#include <stddef.h>
#include "alphabet.h"

/** {@inheritdoc} */
enum dataset_status dataset_internal_read_alphabet(const char *text, struct alphabet *alphabet_out) {
  if (text == NULL || text[0] == '\0') {
    return DATASET_BAD_ARGUMENT;
  }
  alphabet_out->size = 0;
  for (size_t i = 0; i <= UCHAR_MAX; i++) {
    alphabet_out->tokens[i] = ALPHABET_NO_TOKEN;
  }

  // No character stands in it twice, so it has at most as many as a byte has values.
  for (size_t i = 0; text[i] != '\0'; i++) {
    unsigned char byte = (unsigned char)text[i];
    if (alphabet_out->tokens[byte] != ALPHABET_NO_TOKEN) {
      return DATASET_BAD_ARGUMENT;
    }
    alphabet_out->tokens[byte] = (int)i;
    alphabet_out->size++;
  }
  return DATASET_OK;
}

/** {@inheritdoc} */
int dataset_internal_find_token(const struct alphabet *alphabet, char character) {
  unsigned char byte = (unsigned char)character;
  return alphabet->tokens[byte];
}
