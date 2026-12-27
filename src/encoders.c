/**
 * @file encoders.c
 * @brief The library's own three functions for encode.c: numbers to texts, texts to tokens, and
 *   tokens to vectors.
 */

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include <allocator.h>
#include <matrixmath.h>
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
 * @return struct data_entries*
 *   NULL, for the encoder to return.
 */
static struct data_entries* refuse_entry(int reason) {
  errno = reason;
  return NULL;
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
 * Put a new entry into a collection of its own.
 *
 * @param struct data_entry *entry
 *   The entry, or NULL when there was no memory for it. The collection takes it over.
 *
 * @return struct data_entries*
 *   The collection, or NULL with ENOMEM in errno.
 */
static struct data_entries* wrap_entry(struct data_entry *entry) {
  struct data_entries *collection = data_entries_create(1);
  if (data_entries_set(collection, 0, entry) != 0) {
    data_entries_destroy(collection);
    return refuse_entry(ENOMEM);
  }
  return collection;
}

/**
 * Encode an integer as a text of decimal digits.
 *
 * @param const struct data_entry *entry
 *   The entry with the integer.
 * @param void *context
 *   Not used: the digits need no settings.
 *
 * @return struct data_entries*
 *   One entry with the text, or NULL with the reason in errno.
 */
static struct data_entries* encode_number(const struct data_entry *entry, void *context) {
  (void)context;
  const int *number = data_entry_int(entry);
  if (number == NULL) {
    return refuse_entry(EINVAL);
  }
  char *digits = st_itos(*number);
  struct data_entry *text = data_internal_entry_wrap(DATA_ENTRY_TEXT, digits, allocator_free);
  return wrap_entry(text);
}

/** {@inheritdoc} */
struct dataset* dataset_numbers_to_texts(const struct dataset *numbers) {
  return dataset_encode(numbers, encode_number, NULL);
}

/**
 * Create an entry with the token of a character.
 *
 * @param const struct alphabet *alphabet
 *   The alphabet.
 * @param char character
 *   The character.
 *
 * @return struct data_entry*
 *   The entry. NULL with the reason in errno: EINVAL when the character isn't in the alphabet,
 *   and ENOMEM without memory.
 */
static struct data_entry* create_token(const struct alphabet *alphabet, char character) {
  const char *place = memchr(alphabet->characters, character, alphabet->size);
  if (place == NULL) {
    errno = EINVAL;
    return NULL;
  }
  struct data_entry *token = data_entry_create_int((int)(place - alphabet->characters));
  if (token == NULL) {
    errno = ENOMEM;
  }
  return token;
}

/**
 * Fill a collection with the token of each character of a text.
 *
 * @param struct data_entries *tokens
 *   The collection, with one place for each character.
 * @param const char *text
 *   The text.
 * @param const struct alphabet *alphabet
 *   The alphabet.
 *
 * @return int
 *   0 on success; 1 with the reason in errno.
 */
static int fill_with_tokens(struct data_entries *tokens, const char *text, const struct alphabet *alphabet) {
  for (int i = 0; text[i] != '\0'; i++) {
    struct data_entry *token = create_token(alphabet, text[i]);
    if (data_entries_set(tokens, i, token) != 0) {
      return 1;
    }
  }
  return 0;
}

/**
 * Encode a text as the tokens of its characters.
 *
 * @param const struct data_entry *entry
 *   The entry with the text.
 * @param void *context
 *   The alphabet, a const struct alphabet *.
 *
 * @return struct data_entries*
 *   One entry for each character, or NULL with the reason in errno.
 */
static struct data_entries* encode_text(const struct data_entry *entry, void *context) {
  const char *text = data_entry_text(entry);
  if (text == NULL) {
    return refuse_entry(EINVAL);
  }
  size_t length = strlen(text);
  // The size of a collection is an int, and a longer text would become a wrong one.
  if (length > (size_t)INT_MAX) {
    return refuse_entry(ERANGE);
  }
  struct data_entries *tokens = data_entries_create((int)length);
  if (tokens == NULL) {
    return refuse_entry(ENOMEM);
  }
  if (fill_with_tokens(tokens, text, context) != 0) {
    data_entries_destroy(tokens); // It keeps errno.
    return NULL;
  }
  return tokens;
}

/** {@inheritdoc} */
struct dataset* dataset_texts_to_tokens(const struct dataset *texts, const char *alphabet, int alphabet_size) {
  if (alphabet == NULL || alphabet_size < 1) {
    return refuse_arguments();
  }
  // A size that counts the zero byte at the end, or goes behind it, gives vectors that are too long.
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
 * @param void *context
 *   The number of characters in the alphabet, a const int *.
 *
 * @return struct data_entries*
 *   One entry with the vector, or NULL with the reason in errno.
 */
static struct data_entries* encode_token(const struct data_entry *entry, void *context) {
  const int *alphabet_size = context;
  const int *token = data_entry_int(entry);
  if (token == NULL || *token < 0 || *token >= *alphabet_size) {
    return refuse_entry(EINVAL);
  }
  struct data_entry *vector = create_one_hot(*token, *alphabet_size);
  return wrap_entry(vector);
}

/** {@inheritdoc} */
struct dataset* dataset_tokens_to_vectors(const struct dataset *tokens, int alphabet_size) {
  if (alphabet_size < 1) {
    return refuse_arguments();
  }
  int size = alphabet_size;
  return dataset_encode(tokens, encode_token, &size);
}
