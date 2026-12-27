/**
 * @file entry_unit_tests.c
 * @brief The tests of one entry.
 */

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <matrixmath.h>
#include <test.h>
#include "../include/dataset.h"
#include "counted_value.h"
#include "entry_unit_tests.h"

/**
 * The room for the name of a check.
 */
#define NAME_SIZE 64

/**
 * Count the kinds that an entry says to have.
 *
 * @param const struct data_entry *entry
 *   The entry, or NULL.
 *
 * @return int
 *   How many of the four getters give a value.
 */
static int count_kinds(const struct data_entry *entry) {
  int count = data_entry_int(entry) != NULL;
  count += data_entry_text(entry) != NULL;
  count += data_entry_vector(entry) != NULL;
  count += data_entry_value(entry) != NULL;
  return count;
}

/**
 * Check entries with integers.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_integers(void) {
  static const int values[] = {0, 42, -7, INT_MAX, INT_MIN};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(values) / sizeof(values[0]); i++) {
    struct data_entry *entry = data_entry_create_int(values[i]);
    const int *value = data_entry_int(entry);
    int is_right = value != NULL && *value == values[i] && count_kinds(entry) == 1;
    data_entry_destroy(entry);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "%d, and no other kind", values[i]);  // Every int fits.
    failure_count += unit_test_report("data_entry_create_int()", is_right, name);
  }
  return failure_count;
}

/**
 * Check entries with texts.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_texts(void) {
  char original[] = "abc";
  struct data_entry *entry = data_entry_create_text(original);
  original[0] = 'x';
  const char *text = data_entry_text(entry);
  int failure_count = unit_test_text("a text is a copy", text, "abc");
  int kind_count = count_kinds(entry);
  failure_count += unit_test_report("data_entry_create_text()", kind_count == 1, "a text is no other kind");
  data_entry_destroy(entry);

  struct data_entry *empty_entry = data_entry_create_text("");
  const char *empty_text = data_entry_text(empty_entry);
  failure_count += unit_test_text("an empty text", empty_text, "");
  data_entry_destroy(empty_entry);

  struct data_entry *missing_entry = data_entry_create_text(NULL);
  failure_count += unit_test_report("data_entry_create_text()", missing_entry == NULL, "NULL is refused");
  data_entry_destroy(missing_entry);
  return failure_count;
}

/**
 * Check entries with vectors. The memory of each group is counted, so a refused vector that stays
 * is noticed.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_vectors(void) {
  struct vector *vector = vector_create_with_value(2, 0.5);
  struct data_entry *entry = data_entry_create_vector(vector);
  const struct vector *value = data_entry_vector(entry);
  int is_right = value != NULL && value == vector && count_kinds(entry) == 1;
  int failure_count = unit_test_report("data_entry_create_vector()", is_right, "the entry has the vector itself, and no other kind");
  data_entry_destroy(entry);

  struct data_entry *missing_entry = data_entry_create_vector(NULL);
  failure_count += unit_test_report("data_entry_create_vector()", missing_entry == NULL, "NULL is refused");
  data_entry_destroy(missing_entry);

  // Only set to 0, it has neither values nor a count.
  struct vector *bare_vector = allocator_allocate_zeroed(1, sizeof(*bare_vector));
  struct data_entry *bare_entry = data_entry_create_vector(bare_vector);
  failure_count += unit_test_report("data_entry_create_vector()", bare_entry == NULL, "a vector that was only set to 0 is refused, and destroyed");
  data_entry_destroy(bare_entry);
  struct vector *short_vector = vector_create(2);
  if (short_vector != NULL) {
    short_vector->count = 0;
  }
  struct data_entry *short_entry = data_entry_create_vector(short_vector);
  failure_count += unit_test_report("data_entry_create_vector()", short_entry == NULL, "a vector with a count of 0 is refused, and destroyed");
  data_entry_destroy(short_entry);
  return failure_count;
}

/**
 * Check entries with values of the test's own.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_own_values(void) {
  int destroyed_count = 0;
  struct data_entry *entry = counted_value_create(&destroyed_count);
  void *value = data_entry_value(entry);
  int is_right = value == &destroyed_count && count_kinds(entry) == 1 && destroyed_count == 0;
  int failure_count = unit_test_report("data_entry_create()", is_right, "the entry has the value itself, and no other kind");
  data_entry_destroy(entry);
  failure_count += unit_test_report("data_entry_destroy()", destroyed_count == 1, "destroys the value once, with its own function");

  void *block = allocator_allocate(1, 1);
  struct data_entry *block_entry = data_entry_create(block, NULL);
  failure_count += unit_test_report("data_entry_create()", block_entry != NULL, "without a function, a block of liballocator is freed");
  data_entry_destroy(block_entry);

  struct data_entry *missing_entry = data_entry_create(NULL, NULL);
  failure_count += unit_test_report("data_entry_create()", missing_entry == NULL, "a value that is NULL is refused");
  data_entry_destroy(missing_entry);
  return failure_count;
}

/** {@inheritdoc} */
int run_entry_unit_tests(void) {
  int failure_count = check_integers();
  failure_count += check_texts();
  failure_count += check_vectors();
  failure_count += check_own_values();
  int kind_count = count_kinds(NULL);
  failure_count += unit_test_report("the functions that give a value", kind_count == 0, "NULL has none");
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
