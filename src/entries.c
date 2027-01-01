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
 * @brief A collection: to add entries to it, to read them, and to pack it.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <allocator.h>
#include <matrixmath.h>
#include <num_array.h>
#include <num_size.h>
#include "objects.h"

/**
 * An address that is a multiple of it is right for every type.
 */
#define VALUE_ALIGNMENT _Alignof(max_align_t)

/** {@inheritdoc} */
void data_internal_start_entries(struct data_entries *entries, struct entry_lists *lists, enum dataset_status *status) {
  allocator_list_start(&lists->entries, sizeof(struct data_entry));
  allocator_list_start(&lists->values, VALUE_ALIGNMENT);
  lists->status = status;
  *entries = (struct data_entries){.items = NULL, .count = 0, .lists = lists};
}

/** {@inheritdoc} */
void data_internal_clear_entries(struct data_entries *entries) {
  allocator_list_clear(&entries->lists->entries);
  allocator_list_clear(&entries->lists->values);
  entries->count = 0;
}

/** {@inheritdoc} */
void data_internal_free_entries(struct data_entries *entries) {
  allocator_list_free(&entries->lists->entries);
  allocator_list_free(&entries->lists->values);
}

/**
 * Give each entry the address of its value, after the values have moved. They stand in the order of
 * the entries, each one behind the other.
 *
 * @param unsigned char *values
 *   The values, or NULL when no entry has one there.
 * @param struct data_entry *items
 *   The entries.
 * @param size_t count
 *   How many there are.
 */
static void point_to_values(unsigned char *values, struct data_entry *items, size_t count) {
  unsigned char *place = values;
  for (size_t i = 0; i < count; i++) {
    struct data_entry *entry = &items[i];
    if (entry->size > 0) {
      entry->address = place;
      place += num_divide_up(entry->size, VALUE_ALIGNMENT) * VALUE_ALIGNMENT;
    }
    if (entry->type == DATA_ENTRY_VECTOR) {
      entry->vector.items = entry->address;
    }
  }
}

/**
 * Tell whether a collection takes one more entry.
 *
 * @param const struct data_entries *entries
 *   The collection, or NULL.
 *
 * @return bool
 *   true when it does. false for NULL, and when its row could not take an earlier entry.
 */
static bool takes_entries(const struct data_entries *entries) {
  return entries != NULL && *entries->lists->status == DATASET_OK;
}

/**
 * Tell whether an address lies in the memory of a collection. A new entry can move this memory, so
 * the collection can't copy a value from there.
 *
 * @param const struct data_entries *entries
 *   The collection.
 * @param const void *address
 *   The first byte of a value. Its size doesn't matter: a value that begins outside of a block of
 *   memory never reaches into it.
 *
 * @return bool
 *   true when it does, also at a place that no entry uses now.
 */
static bool has_address(const struct data_entries *entries, const void *address) {
  const struct allocator_list *items = &entries->lists->entries;
  const struct allocator_list *values = &entries->lists->values;
  const struct allocator_block blocks[] = {
    allocator_read_items(address, 1, 1),
    allocator_written_items(items->items, items->capacity, items->item_size),
    allocator_written_items(values->items, values->capacity, values->item_size),
  };
  return !allocator_are_apart(blocks, sizeof(blocks) / sizeof(blocks[0]));
}

/**
 * Add the place for a value to a collection.
 *
 * @param struct data_entries *entries
 *   The collection. When its values move, its entries follow them.
 * @param size_t size
 *   The bytes of the value, at least 1.
 *
 * @return void*
 *   The place, or NULL without memory.
 */
static void* add_place(struct data_entries *entries, size_t size) {
  struct allocator_list *values = &entries->lists->values;
  size_t earlier_capacity = values->capacity;
  size_t unit_count = num_divide_up(size, VALUE_ALIGNMENT);
  void *place = allocator_list_add_many(values, unit_count);
  if (values->capacity != earlier_capacity) {
    point_to_values(values->items, entries->items, entries->count);
  }
  return place;
}

/**
 * Add an entry to a collection. When there is no memory for it, the row remembers that.
 *
 * @param struct data_entries *entries
 *   The collection, which takes entries.
 * @param const struct data_entry *entry
 *   The entry, with an address in the values of the collection or none.
 */
static void add_entry(struct data_entries *entries, const struct data_entry *entry) {
  struct data_entry *place = allocator_list_add(&entries->lists->entries);
  if (place == NULL) {
    *entries->lists->status = DATASET_NO_MEMORY;
    return;
  }
  *place = *entry;
  entries->items = entries->lists->entries.items;
  entries->count++;
}

/**
 * Add an entry whose value has an address, and give the place of the value to the caller, who
 * writes it.
 *
 * @param struct data_entries *entries
 *   The collection, which takes entries.
 * @param enum data_entry_type type
 *   The type of the value.
 * @param size_t size
 *   The bytes of the value, at least 1.
 *
 * @return void*
 *   The place, or NULL without memory, which the row remembers then.
 */
static void* add_value(struct data_entries *entries, enum data_entry_type type, size_t size) {
  void *place = add_place(entries, size);
  if (place == NULL) {
    *entries->lists->status = DATASET_NO_MEMORY;
    return NULL;
  }
  const struct data_entry entry = {.type = type, .number = 0, .size = size, .address = place, .vector = {.items = NULL, .count = 0}};
  add_entry(entries, &entry);
  return takes_entries(entries) ? place : NULL;
}

/** {@inheritdoc} */
void data_entries_add_int(struct data_entries *entries, int value) {
  if (!takes_entries(entries)) {
    return;
  }
  const struct data_entry entry = {.type = DATA_ENTRY_INT, .number = value, .size = 0, .address = NULL, .vector = {.items = NULL, .count = 0}};
  add_entry(entries, &entry);
}

/**
 * Add an entry with a copy of some bytes to a collection.
 *
 * @param struct data_entries *entries
 *   The collection, which takes entries.
 * @param enum data_entry_type type
 *   The type of the value.
 * @param const void *bytes
 *   The bytes. The row remembers DATASET_BAD_ARGUMENT for NULL, and for bytes in the memory of the
 *   collection.
 * @param size_t size
 *   How many there are. The row remembers DATASET_BAD_ARGUMENT for 0.
 */
static void add_copy(struct data_entries *entries, enum data_entry_type type, const void *bytes, size_t size) {
  if (bytes == NULL || size == 0 || has_address(entries, bytes)) {
    *entries->lists->status = DATASET_BAD_ARGUMENT;
    return;
  }
  void *place = add_value(entries, type, size);
  if (place != NULL) {
    memcpy(place, bytes, size);
  }
}

/** {@inheritdoc} */
void data_entries_add_text(struct data_entries *entries, const char *text) {
  if (!takes_entries(entries)) {
    return;
  }
  size_t size = (text == NULL) ? 0 : strlen(text) + 1;
  add_copy(entries, DATA_ENTRY_TEXT, text, size);
}

/** {@inheritdoc} */
void data_entries_add_bytes(struct data_entries *entries, const void *bytes, size_t size) {
  if (!takes_entries(entries)) {
    return;
  }
  add_copy(entries, DATA_ENTRY_BYTES, bytes, size);
}

/** {@inheritdoc} */
double* data_internal_add_empty_vector(struct data_entries *entries, size_t count) {
  if (!takes_entries(entries)) {
    return NULL;
  }
  size_t size = allocator_size_multiply(count, sizeof(double));
  double *values = add_value(entries, DATA_ENTRY_VECTOR, size);
  if (values == NULL) {
    return NULL;
  }
  entries->items[entries->count - 1].vector = (struct vector){.items = values, .count = count};
  return values;
}

/** {@inheritdoc} */
void data_entries_add_vector(struct data_entries *entries, const double *values, size_t count) {
  if (!takes_entries(entries)) {
    return;
  }
  if (values == NULL || count == 0 || has_address(entries, values)) {
    *entries->lists->status = DATASET_BAD_ARGUMENT;
    return;
  }
  double *copies = data_internal_add_empty_vector(entries, count);
  if (copies != NULL) {
    num_copy(values, copies, count);
  }
}

/** {@inheritdoc} */
size_t data_entries_count(const struct data_entries *entries) {
  return (entries == NULL) ? 0 : entries->count;
}

/** {@inheritdoc} */
const struct data_entry* data_entries_at(const struct data_entries *entries, size_t index) {
  if (entries == NULL || index >= entries->count) {
    return NULL;
  }
  return &entries->items[index];
}

/** {@inheritdoc} */
enum dataset_status data_entries_write_text(const struct data_entries *entries, FILE *stream) {
  if (entries == NULL || stream == NULL) {
    return DATASET_BAD_ARGUMENT;
  }
  for (size_t i = 0; i < entries->count; i++) {
    if (i > 0 && fprintf(stream, ", ") < 0) {
      return DATASET_WRITE_FAILED;
    }
    enum dataset_status status = data_entry_write_text(&entries->items[i], stream);
    if (status != DATASET_OK) {
      return status;
    }
  }
  return DATASET_OK;
}

/**
 * Tell how many bytes the entries of a collection need, without their values.
 *
 * @param const struct data_entries *entries
 *   The collection.
 *
 * @return size_t
 *   The number of bytes, rounded up so that the values can stand behind them.
 */
static size_t measure_items(const struct data_entries *entries) {
  size_t size = allocator_size_multiply(entries->count, sizeof(struct data_entry));
  size_t unit_count = num_divide_up(size, VALUE_ALIGNMENT);
  return allocator_size_multiply(unit_count, VALUE_ALIGNMENT);
}

/** {@inheritdoc} */
size_t data_internal_measure_entries(const struct data_entries *entries) {
  size_t item_size = measure_items(entries);
  size_t value_size = allocator_size_multiply(entries->lists->values.count, VALUE_ALIGNMENT);
  return allocator_size_add(item_size, value_size);
}

/** {@inheritdoc} */
struct data_entries data_internal_pack_entries(const struct data_entries *entries, unsigned char *place) {
  if (entries->count == 0) {
    return (struct data_entries){.items = NULL, .count = 0, .lists = NULL};
  }
  void *first_place = place;
  struct data_entry *items = first_place;
  memcpy(items, entries->items, entries->count * sizeof(*items));
  const struct allocator_list *values = &entries->lists->values;
  unsigned char *value_place = place + measure_items(entries);
  if (values->count > 0) {
    memcpy(value_place, values->items, values->count * VALUE_ALIGNMENT);
  }
  point_to_values(value_place, items, entries->count);
  return (struct data_entries){.items = items, .count = entries->count, .lists = NULL};
}
