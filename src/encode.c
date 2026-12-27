/**
 * @file encode.c
 * @brief A new dataset out of another one, with each entry encoded.
 */

#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <allocator.h>
#include "objects.h"

/**
 * An encoder, and the reason when it can't go on.
 */
struct encoding {

  /**
   * The function that turns one entry into a new collection, as for dataset_encode().
   *
   * @var struct data_entries *(*encode_entry)(const struct data_entry *entry, void *context).
   */
  struct data_entries *(*encode_entry)(const struct data_entry *entry, void *context);

  /**
   * What the function gets with each call.
   *
   * @var void *context.
   */
  void *context;

  /**
   * Why the encoding stopped, a value of errno. It is kept here until everything is destroyed,
   * because the function that destroys a value can be the program's own and change errno.
   *
   * @var int reason.
   */
  int reason;
};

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
 * Encode one entry with the function of the encoding, and take its collection over.
 *
 * @param struct encoding *encoding
 *   The encoding. It gets the reason when the result is NULL.
 * @param const struct data_entry *raw_entry
 *   The entry, or NULL for an empty place.
 *
 * @return struct data_entries*
 *   The new collection, or NULL.
 */
static struct data_entries *encode_one(struct encoding *encoding, const struct data_entry *raw_entry) {
  // An older reason would pass for that of the function.
  errno = 0;
  struct data_entries *part = encoding->encode_entry(raw_entry, encoding->context);
  int reason = errno;
  if (part == NULL) {
    return stop_encoding(encoding, (reason == 0) ? EINVAL : reason);
  }
  // Another row has it, or it was given before: it would be destroyed twice.
  if (part->is_owned != 0) {
    return stop_encoding(encoding, EINVAL);
  }
  part->is_owned = 1;
  return part;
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
    data_entries_free(parts[i]);
  }
  allocator_free(parts);
}

/**
 * Encode each entry of a collection into a part of its own. The first one that fails ends it.
 *
 * @param struct encoding *encoding
 *   The encoding. It gets the reason when an entry fails.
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
    parts[i] = encode_one(encoding, raw_entries->entries[i]);
    if (parts[i] == NULL) {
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
 * Encode the entries of a collection into its parts, and join them in a new collection.
 *
 * @param struct encoding *encoding
 *   The encoding. It gets the reason when the result is NULL.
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
  int first = 0;
  for (int i = 0; i < raw_entries->size; i++) {
    data_entries_move(collection, first, parts[i]);
    first += parts[i]->size;
  }
  return collection;
}

/**
 * Encode a collection of a row.
 *
 * @param struct encoding *encoding
 *   The encoding. It gets the reason when the result is NULL.
 * @param const struct data_entries *raw_entries
 *   The collection.
 *
 * @return struct data_entries*
 *   The encoded collection, or NULL.
 */
static struct data_entries *encode_collection(struct encoding *encoding, const struct data_entries *raw_entries) {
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
 *   The encoding. It gets the reason when the result is NULL.
 * @param const struct data_row *raw_row
 *   The row.
 *
 * @return struct data_row*
 *   A new row with the encoded inputs and outputs, or NULL.
 */
static struct data_row *encode_row(struct encoding *encoding, const struct data_row *raw_row) {
  struct data_entries *inputs = encode_collection(encoding, raw_row->inputs);
  if (inputs == NULL) {
    return NULL;
  }
  struct data_entries *outputs = encode_collection(encoding, raw_row->outputs);
  if (outputs == NULL) {
    data_entries_destroy(inputs);
    return NULL;
  }
  struct data_row *row = data_row_create_with(inputs, outputs);
  if (row == NULL) {
    encoding->reason = ENOMEM;
  }
  return row;
}

/**
 * Encode every row of a dataset, and add it to another one.
 *
 * @param struct encoding *encoding
 *   The encoding. It gets the reason when a row fails.
 * @param const struct dataset *raw_dataset
 *   The dataset.
 * @param struct dataset *encoded_dataset
 *   The new dataset, without rows.
 *
 * @return int
 *   0 on success; 1 when a row fails.
 */
static int encode_rows(struct encoding *encoding, const struct dataset *raw_dataset, struct dataset *encoded_dataset) {
  for (const struct data_row *raw_row = raw_dataset->first; raw_row != NULL; raw_row = raw_row->next) {
    struct data_row *row = encode_row(encoding, raw_row);
    if (row == NULL) {
      return 1;
    }
    // No row is refused: each one is new, and there are no more of them than in the raw dataset.
    (void)dataset_add_row(encoded_dataset, row);
  }
  return 0;
}

/** {@inheritdoc} */
struct dataset *dataset_encode(const struct dataset *raw_dataset, struct data_entries *(*encode_entry)(const struct data_entry *entry, void *context), void *context) {
  if (raw_dataset == NULL || encode_entry == NULL) {
    errno = EINVAL;
    return NULL;
  }
  struct dataset *encoded_dataset = dataset_create();
  if (encoded_dataset == NULL) {
    errno = ENOMEM;
    return NULL;
  }
  struct encoding encoding = {.encode_entry = encode_entry, .context = context, .reason = 0};
  if (encode_rows(&encoding, raw_dataset, encoded_dataset) != 0) {
    dataset_destroy(encoded_dataset);
    errno = encoding.reason;
    return NULL;
  }
  return encoded_dataset;
}
