/**
 * @file counted_value.c
 * @brief A value of the test's own that counts how often it is destroyed.
 */

#include <stddef.h>
#include "counted_value.h"

/**
 * Count one more end of a value, in place of destroying it.
 *
 * @param void *value
 *   The counter.
 */
static void count_end(void *value) {
  int *destroyed_count = value;
  (*destroyed_count)++;
}

/** {@inheritdoc} */
struct data_entry *counted_value_create(int *destroyed_count) {
  return data_entry_create(destroyed_count, count_end);
}
