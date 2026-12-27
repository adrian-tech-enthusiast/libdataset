/**
 * @file entry.c
 * @brief An entry: one value with its kind, how it is created, read, printed and destroyed. A
 *   program calls it for the values of its rows, and encoders.c for those of a new dataset.
 */

#include <stddef.h>
#include <stdio.h>
#include <allocator.h>
#include <matrixmath.h>
#include <strutils.h>
#include "objects.h"

/** {@inheritdoc} */
struct data_entry* data_internal_entry_wrap(enum data_entry_kind kind, void *value, data_entry_destroy_value_function destroy_value) {
  if (value == NULL) {
    return NULL;
  }
  struct data_entry *entry = allocator_allocate(1, sizeof(*entry));
  if (entry == NULL) {
    destroy_value(value);
    return NULL;
  }
  entry->kind = kind;
  entry->value = value;
  entry->destroy_value = destroy_value;
  entry->place = NULL;
  return entry;
}

/** {@inheritdoc} */
struct data_entry* data_entry_create_int(int value) {
  int *number = allocator_allocate(1, sizeof(*number));
  if (number == NULL) {
    return NULL;
  }
  *number = value;
  return data_internal_entry_wrap(DATA_ENTRY_INT, number, allocator_free);
}

/** {@inheritdoc} */
struct data_entry* data_entry_create_text(const char *text) {
  char *copy = st_copy_string(text);
  return data_internal_entry_wrap(DATA_ENTRY_TEXT, copy, allocator_free);
}

/**
 * Destroy the vector of an entry, with the values that it has in a block of their own.
 *
 * @param void *value
 *   The vector.
 */
static void destroy_vector_value(void *value) {
  struct vector *vector = value;
  vector_destroy(vector);
}

/** {@inheritdoc} */
struct data_entry* data_entry_create_vector(struct vector *vector) {
  if (vector == NULL) {
    return NULL;
  }
  if (vector->items == NULL || vector->count < 1) {
    vector_destroy(vector);
    return NULL;
  }
  return data_internal_entry_wrap(DATA_ENTRY_VECTOR, vector, destroy_vector_value);
}

/** {@inheritdoc} */
struct data_entry* data_entry_create(void *value, data_entry_destroy_value_function destroy_value) {
  if (destroy_value == NULL) {
    return data_internal_entry_wrap(DATA_ENTRY_OWN, value, allocator_free);
  }
  return data_internal_entry_wrap(DATA_ENTRY_OWN, value, destroy_value);
}

/** {@inheritdoc} */
void data_entry_destroy(struct data_entry *entry) {
  if (entry == NULL) {
    return;
  }
  if (entry->place != NULL) {
    *entry->place = NULL;
  }
  entry->destroy_value(entry->value);
  allocator_free(entry);
}

/**
 * Give the value of an entry when it has the right kind.
 *
 * @param const struct data_entry *entry
 *   The entry, or NULL.
 * @param enum data_entry_kind kind
 *   The kind.
 *
 * @return void*
 *   The value. NULL when the entry is NULL or holds something else.
 */
static void* find_value(const struct data_entry *entry, enum data_entry_kind kind) {
  if (entry == NULL || entry->kind != kind) {
    return NULL;
  }
  return entry->value;
}

/** {@inheritdoc} */
const int* data_entry_int(const struct data_entry *entry) {
  return find_value(entry, DATA_ENTRY_INT);
}

/** {@inheritdoc} */
const char* data_entry_text(const struct data_entry *entry) {
  return find_value(entry, DATA_ENTRY_TEXT);
}

/** {@inheritdoc} */
const struct vector* data_entry_vector(const struct data_entry *entry) {
  return find_value(entry, DATA_ENTRY_VECTOR);
}

/** {@inheritdoc} */
void* data_entry_value(const struct data_entry *entry) {
  return find_value(entry, DATA_ENTRY_OWN);
}

/**
 * Print a vector without ending the line, which vector_print() would do.
 *
 * @param const struct vector *vector
 *   The vector.
 */
static void print_vector(const struct vector *vector) {
  const char *separator = "";
  printf("[");
  for (int i = 0; i < vector->count; i++) {
    printf("%s%.13f", separator, vector->items[i]);
    separator = ", ";
  }
  printf("]");
}

/** {@inheritdoc} */
int data_entry_print(const struct data_entry *entry) {
  const int *number = data_entry_int(entry);
  const char *text = data_entry_text(entry);
  const struct vector *vector = data_entry_vector(entry);
  if (number != NULL) {
    printf("%d", *number);
    return 0;
  }
  if (text != NULL) {
    printf("'%s'", text);
    return 0;
  }
  if (vector != NULL) {
    print_vector(vector);
    return 0;
  }
  return 1;
}
