/**
 * @file entries.c
 * @brief One value of a dataset, and a collection of them.
 */

#include <limits.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <allocator.h>
#include <matrixmath.h>
#include "../include/dataset.h"

/**
 * What the library assumes about the machine. A compiler that has it otherwise
 * stops here with the message.
 */
_Static_assert(INT_MAX <= SIZE_MAX, "libdataset needs a size_t that holds every int: the size of a collection becomes a number of blocks");

/** {@inheritdoc} */
struct data_entry *data_entry_create(void *value) {
  struct data_entry *entry = allocator_allocate(1, sizeof(*entry));
  if (entry == NULL) {
    return NULL;
  }
  entry->data = value;
  entry->destroy_value = NULL;
  return entry;
}

/** {@inheritdoc} */
struct data_entry *data_entry_create_int(int value) {
  int *number = allocator_allocate(1, sizeof(*number));
  if (number == NULL) {
    return NULL;
  }
  *number = value;
  struct data_entry *entry = data_entry_create(number);
  if (entry == NULL) {
    allocator_free(number);
  }
  return entry;
}

/**
 * Free the value of an entry: with the entry's own function, or as a plain block when it has
 * none.
 *
 * @param struct data_entry *entry
 *   The entry; it may have no value.
 */
static void destroy_value_of(struct data_entry *entry) {
  if (entry->data == NULL) {
    return;
  }
  if (entry->destroy_value == NULL) {
    allocator_free(entry->data);
    return;
  }
  entry->destroy_value(entry->data);
}

/** {@inheritdoc} */
void data_entry_destroy(struct data_entry *entry) {
  if (entry == NULL) {
    return;
  }
  destroy_value_of(entry);
  allocator_free(entry);
}

/** {@inheritdoc} */
int data_entry_print_int(const struct data_entry *entry) {
  if (entry == NULL || entry->data == NULL) {
    return 1;
  }
  const int *number = entry->data;
  printf("%d", *number);
  return 0;
}

/** {@inheritdoc} */
int data_entry_print_string(const struct data_entry *entry) {
  if (entry == NULL || entry->data == NULL) {
    return 1;
  }
  const char *text = entry->data;
  printf("'%s'", text);
  return 0;
}

/** {@inheritdoc} */
int data_entry_print_vector(const struct data_entry *entry) {
  if (entry == NULL || entry->data == NULL) {
    return 1;
  }
  const struct vector *vector = entry->data;
  vector_print(vector);
  return 0;
}

/**
 * Create the array of a collection, with every entry missing.
 *
 * @param int size
 *   The number of entries, at least 1.
 *
 * @return struct data_entry**
 *   The array, or NULL without memory.
 */
static struct data_entry **create_empty_places(int size) {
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
struct data_entries *data_entries_create(int size) {
  // As a size_t, a negative size would be huge, and only luck would let the allocation fail.
  if (size < 0) {
    return NULL;
  }
  struct data_entries *collection = allocator_allocate(1, sizeof(*collection));
  if (collection == NULL) {
    return NULL;
  }
  collection->size = size;
  collection->entries = NULL;
  // liballocator refuses 0 blocks, and that would look like missing memory.
  if (size == 0) {
    return collection;
  }
  collection->entries = create_empty_places(size);
  if (collection->entries == NULL) {
    allocator_free(collection);
    return NULL;
  }
  return collection;
}

/** {@inheritdoc} */
void data_entries_destroy(struct data_entries *entries) {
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
int data_entries_print(const struct data_entries *entries, int (*print_entry)(const struct data_entry *)) {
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
    // The place of an entry that can't be printed stays empty, and the status tells it.
    if (print_entry(entries->entries[i]) != 0) {
      status = 1;
    }
  }
  return status;
}
