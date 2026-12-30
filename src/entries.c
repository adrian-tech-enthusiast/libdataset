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
 * @file entries.c
 * @brief A collection: a number of places, how an entry gets into one, and how all are printed. A
 *   row has two of them, and an encoder adds entries to those of a new row.
 */

#include <errno.h>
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
struct data_entries* data_internal_entries_create(int size) {
  struct data_entries *entries = allocator_allocate(1, sizeof(*entries));
  if (entries == NULL) {
    return NULL;
  }
  *entries = (struct data_entries){.size = size, .capacity = (size_t)size, .entries = NULL};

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
void data_internal_entries_destroy(struct data_entries *entries) {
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
 * @param struct data_entries *entries
 *   The collection.
 * @param int index
 *   The place, which has room in the array.
 * @param struct data_entry *entry
 *   The entry, which no collection has.
 */
static void fill_place(struct data_entries *entries, int index, struct data_entry *entry) {
  entries->entries[index] = entry;
  entry->collection = entries;
  entry->index = index;
}

/** {@inheritdoc} */
int data_entries_set(struct data_entries *entries, int index, struct data_entry *entry) {
  if (entry == NULL || entry->collection != NULL) {
    return 1;
  }
  if (!has_place(entries, index)) {
    data_entry_destroy(entry);
    return 1;
  }
  data_entry_destroy(entries->entries[index]);
  fill_place(entries, index, entry);
  return 0;
}

/**
 * Make room for one more place at the end of a collection.
 *
 * @param struct data_entries *entries
 *   The collection. Its size stays.
 *
 * @return int
 *   0 on success; 1 without memory, and the collection is as it was then.
 */
static int make_room(struct data_entries *entries) {
  struct data_entry **places = allocator_make_room(entries->entries, (size_t)entries->size, &entries->capacity, sizeof(*places));
  if (places == NULL) {
    return 1;
  }
  entries->entries = places;
  return 0;
}

/**
 * Destroy an entry that a collection doesn't take, and say why.
 *
 * @param struct data_entry *entry
 *   The entry, or NULL.
 * @param int reason
 *   The reason, a value of errno.
 *
 * @return int
 *   1, with the reason in errno.
 */
static int refuse_entry(struct data_entry *entry, int reason) {
  data_entry_destroy(entry);

  // The function that destroys a value can be the program's own and change errno, so it comes last.
  errno = reason;
  return 1;
}

/** {@inheritdoc} */
int data_entries_add(struct data_entries *entries, struct data_entry *entry) {
  if (entry != NULL && entry->collection != NULL) {
    errno = EINVAL;
    return 1;
  }
  if (entries == NULL) {
    return refuse_entry(entry, EINVAL);
  }
  if (entries->size == INT_MAX) {
    return refuse_entry(entry, ERANGE);
  }
  if (entry == NULL || make_room(entries) != 0) {
    return refuse_entry(entry, ENOMEM);
  }
  fill_place(entries, entries->size, entry);
  entries->size++;
  return 0;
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
