/**
 * @file entries_unit_tests.c
 * @brief The tests of a collection.
 */

#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <allocator_counter.h>
#include <test.h>
#include "../include/dataset.h"
#include "counted_value.h"
#include "entries_unit_tests.h"
#include "notation.h"

/**
 * The room for the name of a check.
 */
#define NAME_SIZE 96

/**
 * Compare a collection with a text.
 *
 * @param const char *name
 *   Which check it is.
 * @param const struct data_entries *entries
 *   The collection.
 * @param const char *expected
 *   The text of the collection that is expected.
 *
 * @return int
 *   The number of checks that failed: 0 or 1.
 */
static int check_entries(const char *name, const struct data_entries *entries, const char *expected) {
  char actual[NOTATION_SIZE];
  notation_write_entries(entries, actual);
  return unit_test_text(name, actual, expected);
}

/**
 * Set a new integer.
 *
 * @param struct data_entries *entries
 *   The collection, or NULL.
 * @param int index
 *   The place.
 * @param int value
 *   The integer.
 *
 * @return int
 *   What data_entries_set() gives.
 */
static int set_integer(struct data_entries *entries, int index, int value) {
  struct data_entry *entry = data_entry_create_int(value);
  return data_entries_set(entries, index, entry);
}

/**
 * Check the sizes that a collection can have.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_sizes(void) {
  static const char *const expected[] = {"", "_", "_ _ _"};
  static const int sizes[] = {0, 1, 3};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
    struct data_entries *entries = data_entries_create(sizes[i]);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "a collection with %d places", sizes[i]); // Every int fits.
    int is_right = entries != NULL && data_entries_size(entries) == sizes[i];
    failure_count += unit_test_report("data_entries_create()", is_right, name);
    failure_count += check_entries(name, entries, expected[i]);
    data_entries_destroy(entries);
  }

  // A size that reaches liballocator is refused there too, but only by luck.
  const struct allocator_counter *counter = allocator_counter_of_program();
  static const int wrong_sizes[] = {-1, INT_MIN};
  for (size_t i = 0; i < sizeof(wrong_sizes) / sizeof(wrong_sizes[0]); i++) {
    size_t earlier_count = allocator_counter_calls(counter);
    struct data_entries *entries = data_entries_create(wrong_sizes[i]);
    size_t call_count = allocator_counter_calls(counter);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "%d places are refused before the first request for memory", wrong_sizes[i]); // Every int fits.
    failure_count += unit_test_report("data_entries_create()", entries == NULL && call_count == earlier_count, name);
    data_entries_destroy(entries);
  }
  int size = data_entries_size(NULL);
  return failure_count + unit_test_report("data_entries_size()", size == 0, "NULL has no places");
}

/**
 * Check entries that find their place, and an earlier entry that leaves it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_places(void) {
  struct data_entries *entries = data_entries_create(3);
  int wrong_count = (set_integer(entries, 0, 5) != 0);
  wrong_count += (set_integer(entries, 2, 7) != 0);
  int failure_count = check_entries("the first and the last place", entries, "5 _ 7");
  int destroyed_count = 0;
  struct data_entry *counted_entry = counted_value_create(&destroyed_count);
  wrong_count += (data_entries_set(entries, 1, counted_entry) != 0);
  wrong_count += (destroyed_count != 0);
  wrong_count += (set_integer(entries, 1, 6) != 0);
  failure_count += unit_test_report("data_entries_set()", wrong_count == 0 && destroyed_count == 1, "destroys the entry that was there");
  failure_count += check_entries("another entry at the same place", entries, "5 6 7");
  data_entries_destroy(entries);
  return failure_count;
}

/**
 * Check places that a collection doesn't have.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_missing_places(void) {
  static const int indexes[] = {-1, 2, INT_MAX, INT_MIN};
  struct data_entries *entries = data_entries_create(2);
  int wrong_count = (set_integer(entries, 0, 5) != 0);
  int failure_count = unit_test_report("data_entries_set()", wrong_count == 0, "an entry for the tests of places");
  for (size_t i = 0; i < sizeof(indexes) / sizeof(indexes[0]); i++) {
    int destroyed_count = 0;
    struct data_entry *entry = counted_value_create(&destroyed_count);
    int status = data_entries_set(entries, indexes[i], entry);
    const struct data_entry *found_entry = data_entries_get(entries, indexes[i]);
    char name[NAME_SIZE];
    (void)snprintf(name, sizeof(name), "refuses the place %d, and destroys the entry", indexes[i]); // Every int fits, here and below.
    failure_count += unit_test_report("data_entries_set()", status == 1 && destroyed_count == 1, name);
    (void)snprintf(name, sizeof(name), "has nothing at the place %d", indexes[i]);
    failure_count += unit_test_report("data_entries_get()", found_entry == NULL, name);
  }
  failure_count += check_entries("no refusal changes the collection", entries, "5 _");
  data_entries_destroy(entries);
  return failure_count;
}

/**
 * Check what is refused because a pointer is NULL.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_missing_objects(void) {
  int destroyed_count = 0;
  struct data_entry *entry = counted_value_create(&destroyed_count);
  int status = data_entries_set(NULL, 0, entry);
  int failure_count = unit_test_report("data_entries_set()", status == 1 && destroyed_count == 1, "without a collection, the entry is destroyed");
  const struct data_entry *found_entry = data_entries_get(NULL, 0);
  failure_count += unit_test_report("data_entries_get()", found_entry == NULL, "gives nothing without a collection");
  struct data_entries *entries = data_entries_create(1);
  int wrong_count = (set_integer(entries, 0, 5) != 0);
  status = data_entries_set(entries, 0, NULL);
  failure_count += unit_test_report("data_entries_set()", wrong_count == 0 && status == 1, "refuses an entry that is NULL");
  failure_count += check_entries("the entry before it stays", entries, "5");
  data_entries_destroy(entries);
  data_entries_destroy(NULL);
  return failure_count;
}

/**
 * Check that an entry stands in one place only.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_taken_entry(void) {
  int destroyed_count = 0;
  struct data_entry *entry = counted_value_create(&destroyed_count);
  struct data_entries *entries = data_entries_create(2);
  struct data_entries *other_entries = data_entries_create(1);
  int first_status = data_entries_set(entries, 0, entry);
  int same_status = data_entries_set(entries, 0, entry);
  int next_status = data_entries_set(entries, 1, entry);
  int other_status = data_entries_set(other_entries, 0, entry);
  int outside_status = data_entries_set(NULL, 0, entry);
  int failure_count = unit_test_report("data_entries_set()", first_status == 0 && same_status == 1, "refuses an entry that stands at this place");
  failure_count += unit_test_report("data_entries_set()", next_status == 1 && other_status == 1, "refuses an entry that stands at another place");
  failure_count += unit_test_report("data_entries_set()", outside_status == 1 && destroyed_count == 0, "leaves the entry where it is");
  failure_count += check_entries("the first place", entries, "# _");
  failure_count += check_entries("the other collection", other_entries, "_");

  // Now the entry leaves its place on its own.
  data_entry_destroy(entry);
  failure_count += check_entries("an entry that is destroyed leaves an empty place", entries, "_ _");
  data_entries_destroy(entries);
  data_entries_destroy(other_entries);
  return failure_count + unit_test_report("data_entry_destroy()", destroyed_count == 1, "and its collection doesn't destroy it again");
}

/** {@inheritdoc} */
int run_entries_unit_tests(void) {
  int failure_count = check_sizes();
  failure_count += check_places();
  failure_count += check_missing_places();
  failure_count += check_missing_objects();
  failure_count += check_taken_entry();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
