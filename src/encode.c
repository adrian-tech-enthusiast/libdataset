/**
 * @file encode.c
 * @brief New datasets out of a dataset, with each value encoded.
 */

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <string.h>
#include <allocator.h>
#include <matrixmath.h>
#include <strutils.h>
#include "../include/dataset.h"

/**
 * An encoder with its tokens, and the reason when it can't go on.
 */
struct encoding {

  /**
   * The tokens, or NULL for an encoder that needs none.
   *
   * @var const char *tokens.
   */
  const char *tokens;

  /**
   * The number of tokens.
   *
   * @var int tokens_size.
   */
  int tokens_size;

  /**
   * The function that turns one entry into a new collection. It gives NULL with the reason in
   * errno.
   *
   * @var struct data_entries *(*encode_entry)(const struct data_entry *entry, const char *tokens, int tokens_size).
   */
  struct data_entries *(*encode_entry)(const struct data_entry *entry, const char *tokens, int tokens_size);

  /**
   * Why the encoding stopped, a value of errno. It is kept here until everything is freed,
   * because the function that frees a value can be the caller's own and change errno.
   *
   * @var int reason.
   */
  int reason;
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
static struct data_entries *refuse_entry(int reason) {
  errno = reason;
  return NULL;
}

/**
 * Find a character among the tokens.
 *
 * @param char character
 *   The character.
 * @param const char *tokens
 *   The tokens, or NULL.
 * @param int tokens_size
 *   The number of tokens.
 *
 * @return int
 *   The index of the first token that equals it, or -1.
 */
static int find_token_index(char character, const char *tokens, int tokens_size) {
  if (tokens == NULL) {
    return -1;
  }
  for (int i = 0; i < tokens_size; i++) {
    if (tokens[i] == character) {
      return i;
    }
  }
  return -1;
}

/**
 * Fill a collection with the token index of each character of a text.
 *
 * @param struct data_entries *indexes
 *   The collection, with one empty place for each character.
 * @param const char *text
 *   The text.
 * @param const char *tokens
 *   The tokens, or NULL.
 * @param int tokens_size
 *   The number of tokens.
 *
 * @return int
 *   0 on success; EINVAL when a character is no token, and ENOMEM without memory.
 */
static int fill_with_token_indexes(struct data_entries *indexes, const char *text, const char *tokens, int tokens_size) {
  for (int i = 0; i < indexes->size; i++) {
    int index = find_token_index(text[i], tokens, tokens_size);
    if (index < 0) {
      return EINVAL;
    }
    indexes->entries[i] = data_entry_create_int(index);
    if (indexes->entries[i] == NULL) {
      return ENOMEM;
    }
  }
  return 0;
}

/**
 * Encode a text into one entry for each character: its index among the tokens.
 *
 * @param const struct data_entry *entry
 *   The entry with the text.
 * @param const char *tokens
 *   The tokens.
 * @param int tokens_size
 *   The number of tokens.
 *
 * @return struct data_entries*
 *   The indexes. NULL with the reason in errno when the text is missing or too long, a character
 *   is no token, or the memory is missing.
 */
static struct data_entries *encode_text_as_indexes(const struct data_entry *entry, const char *tokens, int tokens_size) {
  if (entry == NULL || entry->data == NULL) {
    return refuse_entry(EINVAL);
  }
  const char *text = entry->data;
  size_t length = strlen(text);
  // The size of a collection is an int, and a longer text would become a wrong one.
  if (length > (size_t)INT_MAX) {
    return refuse_entry(ERANGE);
  }
  struct data_entries *indexes = data_entries_create((int)length);
  if (indexes == NULL) {
    return refuse_entry(ENOMEM);
  }
  int reason = fill_with_token_indexes(indexes, text, tokens, tokens_size);
  if (reason != 0) {
    data_entries_destroy(indexes);
    return refuse_entry(reason);
  }
  return indexes;
}

/**
 * Put a new entry into a collection of its own.
 *
 * @param struct data_entry *entry
 *   The entry, or NULL when there was no memory for it. It is destroyed when it finds no place.
 *
 * @return struct data_entries*
 *   The collection, or NULL with ENOMEM in errno.
 */
static struct data_entries *wrap_entry(struct data_entry *entry) {
  if (entry == NULL) {
    return refuse_entry(ENOMEM);
  }
  struct data_entries *collection = data_entries_create(1);
  if (collection == NULL) {
    data_entry_destroy(entry);
    return refuse_entry(ENOMEM);
  }
  collection->entries[0] = entry;
  return collection;
}

/**
 * Create an entry with a number as decimal digits.
 *
 * @param int number
 *   The number.
 *
 * @return struct data_entry*
 *   The entry, or NULL without memory: every int has a text.
 */
static struct data_entry *create_digits_entry(int number) {
  char *digits = st_itos(number);
  if (digits == NULL) {
    return NULL;
  }
  struct data_entry *entry = data_entry_create(digits);
  if (entry == NULL) {
    allocator_free(digits);
  }
  return entry;
}

/**
 * Encode an integer into one entry with its digits.
 *
 * @param const struct data_entry *entry
 *   The entry with the integer.
 * @param const char *tokens
 *   Not used: the digits need no tokens.
 * @param int tokens_size
 *   Not used either.
 *
 * @return struct data_entries*
 *   The digits, or NULL with the reason in errno when the integer or the memory is missing.
 */
static struct data_entries *encode_int_as_digits(const struct data_entry *entry, const char *tokens, int tokens_size) {
  (void)tokens;
  (void)tokens_size;
  if (entry == NULL || entry->data == NULL) {
    return refuse_entry(EINVAL);
  }
  const int *number = entry->data;
  struct data_entry *digits = create_digits_entry(*number);
  return wrap_entry(digits);
}

/**
 * Destroy the vector of an entry, with the items that it has in a block of their own.
 *
 * @param void *value
 *   The vector.
 */
static void destroy_vector_value(void *value) {
  struct vector *vector = value;
  vector_destroy(vector);
}

/**
 * Create an entry with a one-hot vector: 1 at one index, and 0 everywhere else.
 *
 * @param int index
 *   The index of the 1, below the size.
 * @param int size
 *   The number of values.
 *
 * @return struct data_entry*
 *   The entry, or NULL without memory.
 */
static struct data_entry *create_one_hot_entry(int index, int size) {
  struct vector *vector = vector_create_zeros(size);
  if (vector == NULL) {
    return NULL;
  }
  // The status says nothing new: the index is inside the vector.
  (void)vector_set(vector, index, 1);
  struct data_entry *entry = data_entry_create(vector);
  if (entry == NULL) {
    vector_destroy(vector);
    return NULL;
  }
  entry->destroy_value = destroy_vector_value;
  return entry;
}

/**
 * Encode an integer into one entry with a one-hot vector.
 *
 * @param const struct data_entry *entry
 *   The entry with the integer: the index of a token.
 * @param const char *tokens
 *   Not used: only their number matters.
 * @param int tokens_size
 *   The number of tokens, which is the size of the vector.
 *
 * @return struct data_entries*
 *   The vector, or NULL with the reason in errno when the integer is missing, or is no index of
 *   a token, or the memory is missing.
 */
static struct data_entries *encode_int_as_one_hot(const struct data_entry *entry, const char *tokens, int tokens_size) {
  (void)tokens;
  if (entry == NULL || entry->data == NULL) {
    return refuse_entry(EINVAL);
  }
  const int *index = entry->data;
  if (*index < 0 || *index >= tokens_size) {
    return refuse_entry(EINVAL);
  }
  struct data_entry *one_hot = create_one_hot_entry(*index, tokens_size);
  return wrap_entry(one_hot);
}

/**
 * Create the array for the encoded parts of a collection, with every part missing.
 *
 * @param int count
 *   The number of parts: one for each raw entry.
 *
 * @return struct data_entries**
 *   The array, or NULL without memory.
 */
static struct data_entries **create_parts(int count) {
  struct data_entries **parts = allocator_allocate((size_t)count, sizeof(*parts));
  if (parts == NULL) {
    return NULL;
  }
  for (int i = 0; i < count; i++) {
    parts[i] = NULL;
  }
  return parts;
}

/**
 * Destroy the parts of a collection, with the entries that are still in them.
 *
 * @param struct data_entries **parts
 *   The parts; one that is missing is NULL.
 * @param int count
 *   The number of parts.
 */
static void destroy_parts(struct data_entries **parts, int count) {
  for (int i = 0; i < count; i++) {
    data_entries_destroy(parts[i]);
  }
  allocator_free(parts);
}

/**
 * Keep the reason why an encoding stops.
 *
 * @param struct encoding *encoding
 *   The encoding.
 * @param int reason
 *   The reason, a value of errno.
 *
 * @return struct data_entries*
 *   NULL, for the caller to return.
 */
static struct data_entries *stop_encoding(struct encoding *encoding, int reason) {
  encoding->reason = reason;
  return NULL;
}

/**
 * Encode each entry of a collection into a part of its own. The first one that fails ends it.
 *
 * @param struct encoding *encoding
 *   The encoder. It gets the reason when an entry fails.
 * @param const struct data_entries *raw_entries
 *   The entries.
 * @param struct data_entries **parts
 *   The place for the parts, one for each entry.
 *
 * @return int
 *   The number of entries in all parts together, or -1.
 */
static int encode_parts(struct encoding *encoding, const struct data_entries *raw_entries, struct data_entries **parts) {
  int total = 0;
  for (int i = 0; i < raw_entries->size; i++) {
    parts[i] = encoding->encode_entry(raw_entries->entries[i], encoding->tokens, encoding->tokens_size);
    if (parts[i] == NULL) {
      encoding->reason = errno;
      return -1;
    }
    // Each part fits an int, but their total may not.
    if (parts[i]->size > INT_MAX - total) {
      encoding->reason = ERANGE;
      return -1;
    }
    total += parts[i]->size;
  }
  return total;
}

/**
 * Move the entries of all parts into a collection, in their order. The parts are empty then.
 *
 * @param struct data_entries *collection
 *   The collection, with one empty place for each entry.
 * @param struct data_entries **parts
 *   The parts.
 * @param int count
 *   The number of parts.
 */
static void move_entries(struct data_entries *collection, struct data_entries **parts, int count) {
  int place = 0;
  for (int i = 0; i < count; i++) {
    for (int j = 0; j < parts[i]->size; j++) {
      collection->entries[place] = parts[i]->entries[j];
      place++;
    }
    // Whoever destroys the part now leaves the entries alone: they have a new owner.
    parts[i]->size = 0;
  }
}

/**
 * Encode the entries of a collection into its parts, and join them in a new collection.
 *
 * @param struct encoding *encoding
 *   The encoder. It gets the reason when the result is NULL.
 * @param const struct data_entries *raw_entries
 *   The entries.
 * @param struct data_entries **parts
 *   The place for the parts, one for each entry. The caller destroys them.
 *
 * @return struct data_entries*
 *   The encoded entries, or NULL.
 */
static struct data_entries *encode_and_join(struct encoding *encoding, const struct data_entries *raw_entries, struct data_entries **parts) {
  int total = encode_parts(encoding, raw_entries, parts);
  if (total < 0) {
    return NULL;
  }
  struct data_entries *collection = data_entries_create(total);
  if (collection == NULL) {
    return stop_encoding(encoding, ENOMEM);
  }
  move_entries(collection, parts, raw_entries->size);
  return collection;
}

/**
 * Encode a collection of a row.
 *
 * @param struct encoding *encoding
 *   The encoder. It gets the reason when the result is NULL.
 * @param const struct data_entries *raw_entries
 *   The collection. NULL is refused, because every row needs both of its collections.
 *
 * @return struct data_entries*
 *   The encoded collection, or NULL.
 */
static struct data_entries *encode_collection(struct encoding *encoding, const struct data_entries *raw_entries) {
  if (raw_entries == NULL) {
    return stop_encoding(encoding, EINVAL);
  }
  // liballocator refuses 0 blocks, so an empty collection has no parts.
  if (raw_entries->size == 0) {
    struct data_entries *empty = data_entries_create(0);
    return (empty == NULL) ? stop_encoding(encoding, ENOMEM) : empty;
  }
  struct data_entries **parts = create_parts(raw_entries->size);
  if (parts == NULL) {
    return stop_encoding(encoding, ENOMEM);
  }
  struct data_entries *collection = encode_and_join(encoding, raw_entries, parts);
  destroy_parts(parts, raw_entries->size);
  return collection;
}

/**
 * Encode a row.
 *
 * @param struct encoding *encoding
 *   The encoder. It gets the reason when the result is NULL.
 * @param const struct data_row *raw_row
 *   The row.
 *
 * @return struct data_row*
 *   A new row with the encoded inputs and outputs, or NULL.
 */
static struct data_row *encode_row(struct encoding *encoding, const struct data_row *raw_row) {
  struct data_row *row = data_row_create();
  if (row == NULL) {
    encoding->reason = ENOMEM;
    return NULL;
  }
  row->inputs = encode_collection(encoding, raw_row->inputs);
  if (row->inputs != NULL) {
    row->outputs = encode_collection(encoding, raw_row->outputs);
  }
  if (row->outputs == NULL) {
    data_row_destroy(row);
    return NULL;
  }
  return row;
}

/**
 * Encode every row of a dataset, and append it to another one.
 *
 * @param struct encoding *encoding
 *   The encoder. It gets the reason when a row fails.
 * @param const struct dataset *raw_dataset
 *   The dataset.
 * @param struct dataset *encoded_dataset
 *   The new dataset, without rows.
 *
 * @return int
 *   0 on success; 1 when a row fails.
 */
static int encode_rows(struct encoding *encoding, const struct dataset *raw_dataset, struct dataset *encoded_dataset) {
  for (const struct data_row *raw_row = raw_dataset->iterator; raw_row != NULL; raw_row = raw_row->next) {
    struct data_row *row = encode_row(encoding, raw_row);
    if (row == NULL) {
      return 1;
    }
    // No row is refused: each one is new, and there are no more of them than in the raw dataset.
    (void)dataset_append_row(encoded_dataset, row);
  }
  return 0;
}

/** {@inheritdoc} */
struct dataset *dataset_encode(const struct dataset *raw_dataset, const char *tokens, int tokens_size, struct data_entries *(*encode_entry)(const struct data_entry *, const char *, int)) {
  if (raw_dataset == NULL || encode_entry == NULL) {
    errno = EINVAL;
    return NULL;
  }
  struct dataset *encoded_dataset = dataset_create();
  if (encoded_dataset == NULL) {
    errno = ENOMEM;
    return NULL;
  }
  struct encoding encoding = {.tokens = tokens, .tokens_size = tokens_size, .encode_entry = encode_entry, .reason = 0};
  if (encode_rows(&encoding, raw_dataset, encoded_dataset) != 0) {
    dataset_destroy(encoded_dataset);
    errno = encoding.reason;
    return NULL;
  }
  return encoded_dataset;
}

/** {@inheritdoc} */
struct dataset *dataset_int_encode(const struct dataset *string_dataset, const char *tokens, int tokens_size) {
  return dataset_encode(string_dataset, tokens, tokens_size, encode_text_as_indexes);
}

/** {@inheritdoc} */
struct dataset *dataset_string_encode(const struct dataset *int_dataset) {
  return dataset_encode(int_dataset, NULL, 0, encode_int_as_digits);
}

/** {@inheritdoc} */
struct dataset *dataset_one_hot_encode(const struct dataset *int_encoded_dataset, int tokens_size) {
  return dataset_encode(int_encoded_dataset, NULL, tokens_size, encode_int_as_one_hot);
}
