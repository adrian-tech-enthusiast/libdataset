/**
 * @file entries.c
 * @brief A collection: a number of places, how an entry gets into one, and how all are printed. A
 *   row has two of them, and each encoder answers with one.
 */

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <allocator.h>
#include "objects.h"

/**
 * What the library assumes about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(INT_MAX <= SIZE_MAX, "libdataset needs a size_t that holds every int: the size of a collection becomes a number of blocks");

/**
 * Create the places of a collection, all of them empty.
 *
 * @param int size
 *   The number of places, at least 1.
 *
 * @return struct data_entry**
 *   The places, or NULL without memory.
 */
static struct data_entry** create_places(int size) {
  struct data_entry **places = allocator_allocate((size_t)size, sizeof(*places));
  if (places == NULL) {
    return NULL;
  }
  for (int i = 0; i < size; i++) {
    places[i] = NULL;
  }
  return places;
}

/** {@inheritdoc} */
struct data_entries* data_entries_create(int size) {
  // As a size_t, a negative size would be huge, and only luck would let the allocation fail.
  if (size < 0) {
    return NULL;
  }
  struct data_entries *entries = allocator_allocate(1, sizeof(*entries));
  if (entries == NULL) {
    return NULL;
  }
  *entries = (struct data_entries){.size = size, .entries = NULL, .is_owned = 0};

  // liballocator refuses 0 blocks, and that would look like missing memory.
  if (size == 0) {
    return entries;
  }
  entries->entries = create_places(size);
  if (entries->entries == NULL) {
    allocator_free(entries);
    return NULL;
  }
  return entries;
}

/** {@inheritdoc} */
void data_internal_entries_free(struct data_entries *entries) {
  if (entries == NULL) {
    return;
  }
  for (int i = 0; i < entries->size; i++) {
    data_entry_destroy(entries->entries[i]);
  }
  allocator_free(entries->entries);
  allocator_free(entries);
}

/** {@inheritdoc} */
void data_entries_destroy(struct data_entries *entries) {
  if (entries == NULL || entries->is_owned != 0) {
    return;
  }
  data_internal_entries_free(entries);
}

/** {@inheritdoc} */
int data_entries_size(const struct data_entries *entries) {
  if (entries == NULL) {
    return 0;
  }
  return entries->size;
}

/**
 * Tell whether a collection has a place.
 *
 * @param const struct data_entries *entries
 *   The collection, or NULL, which has none.
 * @param int index
 *   The place.
 *
 * @return int
 *   1 when it has, otherwise 0.
 */
static int has_place(const struct data_entries *entries, int index) {
  return entries != NULL && index >= 0 && index < entries->size;
}

/** {@inheritdoc} */
const struct data_entry* data_entries_get(const struct data_entries *entries, int index) {
  if (!has_place(entries, index)) {
    return NULL;
  }
  return entries->entries[index];
}

/**
 * Put an entry at an empty place.
 *
 * @param struct data_entry **place
 *   The place.
 * @param struct data_entry *entry
 *   The entry, or NULL, which leaves the place empty.
 */
static void fill_place(struct data_entry **place, struct data_entry *entry) {
  *place = entry;
  if (entry != NULL) {
    entry->place = place;
  }
}

/** {@inheritdoc} */
int data_entries_set(struct data_entries *entries, int index, struct data_entry *entry) {
  if (entry == NULL || entry->place != NULL) {
    return 1;
  }
  if (!has_place(entries, index)) {
    data_entry_destroy(entry);
    return 1;
  }
  data_entry_destroy(entries->entries[index]);
  fill_place(&entries->entries[index], entry);
  return 0;
}

/** {@inheritdoc} */
void data_internal_entries_move(struct data_entries *target, int first, struct data_entries *source) {
  for (int i = 0; i < source->size; i++) {
    fill_place(&target->entries[first + i], source->entries[i]);
    source->entries[i] = NULL;
  }
}

/** {@inheritdoc} */
int data_entries_print(const struct data_entries *entries, data_entry_print_function print_entry) {
  if (entries == NULL || print_entry == NULL) {
    return 1;
  }
  int status = 0;
  const char *separator = "";
  for (int i = 0; i < entries->size; i++) {
    if (entries->entries[i] == NULL) {
      continue;
    }
    printf("%s", separator);
    separator = ", ";
    if (print_entry(entries->entries[i]) != 0) {
      status = 1;
    }
  }
  return status;
}
