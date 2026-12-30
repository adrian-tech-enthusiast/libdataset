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
 * @file encoders.c
 * @brief The library's own three functions for encode.c: numbers to texts, texts to tokens, and
 *   tokens to vectors.
 */

#include <errno.h>
#include <stddef.h>
#include <string.h>
#include <allocator.h>
#include <matrixmath.h>
#include <num.h>
#include <strutils.h>
#include "objects.h"

/**
 * The characters that have a token.
 */
struct alphabet {

  /**
   * The characters. There may be no zero byte behind them.
   *
   * @var const char *characters.
   */
  const char *characters;

  /**
   * How many there are.
   *
   * @var size_t size.
   */
  size_t size;
};

/**
 * Say why an encoder refuses an entry.
 *
 * @param int reason
 *   The reason, a value of errno.
 *
 * @return int
 *   1, for the encoder to return, with the reason in errno.
 */
static int refuse_entry(int reason) {
  errno = reason;
  return 1;
}

/**
 * Say that a dataset can't be encoded with these arguments.
 *
 * @return struct dataset*
 *   NULL, with EINVAL in errno.
 */
static struct dataset* refuse_arguments(void) {
  errno = EINVAL;
  return NULL;
}

/**
 * Encode an integer as a text of decimal digits.
 *
 * @param const struct data_entry *entry
 *   The entry with the integer.
 * @param struct data_entries *encoded
 *   The collection that gets one entry with the text.
 * @param void *context
 *   Not used: the digits need no settings.
 *
 * @return int
 *   0 on success; 1 with the reason in errno.
 */
static int encode_number(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  (void)context;
  const int *number = data_entry_int(entry);
  if (number == NULL) {
    return refuse_entry(EINVAL);
  }
  char *digits = st_itos(*number);
  struct data_entry *text_entry = data_internal_entry_wrap(DATA_ENTRY_TEXT, digits, allocator_free);
  return data_entries_add(encoded, text_entry);
}

/** {@inheritdoc} */
struct dataset* dataset_numbers_to_texts(const struct dataset *numbers) {
  return dataset_encode(numbers, encode_number, NULL);
}

/**
 * Add the token of a character to a collection.
 *
 * @param struct data_entries *encoded
 *   The collection.
 * @param char character
 *   The character.
 * @param const struct alphabet *alphabet
 *   The alphabet.
 *
 * @return int
 *   0 on success; 1 with the reason in errno, which is EINVAL when the character isn't in the
 *   alphabet.
 */
static int add_token(struct data_entries *encoded, char character, const struct alphabet *alphabet) {
  const char *place = memchr(alphabet->characters, character, alphabet->size);
  if (place == NULL) {
    return refuse_entry(EINVAL);
  }
  struct data_entry *token_entry = data_entry_create_int((int)(place - alphabet->characters));
  return data_entries_add(encoded, token_entry);
}

/**
 * Encode a text as the tokens of its characters.
 *
 * @param const struct data_entry *entry
 *   The entry with the text.
 * @param struct data_entries *encoded
 *   The collection that gets one entry for each character.
 * @param void *context
 *   The alphabet, a const struct alphabet *.
 *
 * @return int
 *   0 on success; 1 with the reason in errno.
 */
static int encode_text(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  const char *text = data_entry_text(entry);
  if (text == NULL) {
    return refuse_entry(EINVAL);
  }

  // The collection would refuse one token too many as well, but only after 2 billion others.
  size_t length = strlen(text);
  if (!num_fits_int(length)) {
    return refuse_entry(ERANGE);
  }
  for (size_t i = 0; i < length; i++) {
    if (add_token(encoded, text[i], context) != 0) {
      return 1;
    }
  }
  return 0;
}

/** {@inheritdoc} */
struct dataset* dataset_texts_to_tokens(const struct dataset *texts, const char *alphabet, int alphabet_size) {
  if (alphabet == NULL || alphabet_size < 1) {
    return refuse_arguments();
  }

  // A size that counts the zero byte at the end, or goes behind it, is no number of characters.
  if (memchr(alphabet, '\0', (size_t)alphabet_size) != NULL) {
    return refuse_arguments();
  }
  struct alphabet characters = {.characters = alphabet, .size = (size_t)alphabet_size};
  return dataset_encode(texts, encode_text, &characters);
}

/**
 * Create an entry with a one-hot vector.
 *
 * @param int token
 *   The place of the 1, below the size.
 * @param int size
 *   The number of values.
 *
 * @return struct data_entry*
 *   The entry, or NULL without memory.
 */
static struct data_entry* create_one_hot(int token, int size) {
  struct vector *vector = vector_create(size);
  if (vector == NULL) {
    return NULL;
  }
  vector->items[token] = 1;
  return data_entry_create_vector(vector);
}

/**
 * Encode a token as a one-hot vector.
 *
 * @param const struct data_entry *entry
 *   The entry with the token.
 * @param struct data_entries *encoded
 *   The collection that gets one entry with the vector.
 * @param void *context
 *   The number of characters in the alphabet, a const int *.
 *
 * @return int
 *   0 on success; 1 with the reason in errno.
 */
static int encode_token(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  const int *alphabet_size = context;
  const int *token = data_entry_int(entry);
  if (token == NULL || *token < 0 || *token >= *alphabet_size) {
    return refuse_entry(EINVAL);
  }
  struct data_entry *vector_entry = create_one_hot(*token, *alphabet_size);
  return data_entries_add(encoded, vector_entry);
}

/** {@inheritdoc} */
struct dataset* dataset_tokens_to_vectors(const struct dataset *tokens, int alphabet_size) {
  if (alphabet_size < 1) {
    return refuse_arguments();
  }
  int size = alphabet_size;
  return dataset_encode(tokens, encode_token, &size);
}
