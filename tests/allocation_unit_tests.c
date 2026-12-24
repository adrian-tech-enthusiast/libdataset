#include <errno.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <test.h>
#include "../include/dataset.h"
#include "allocation_unit_tests.h"

/**
 * Room for the name of a check: its text and some numbers.
 */
#define NAME_SIZE 192

/**
 * One job that creates something, and frees it.
 */
struct creating_job {
  /**
   * What the job is, for the lines of its checks.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Does the job. 0 says that everything was created, and 1 that the memory was
   * missing.
   *
   * @var int (*run)(void).
   */
  int (*run)(void);

  /**
   * How often the job asks for memory.
   *
   * @var size_t call_count.
   */
  size_t call_count;
};

/**
 * Creates an entry with an integer.
 *
 * @return int
 *   0 on success, otherwise 1.
 */
static int create_entry(void) {
  struct data_entry *entry = data_entry_create_int(7);
  const int status = (entry == NULL) ? 1 : 0;
  data_entry_destroy(entry);
  return status;
}

/**
 * Creates a collection with two slots.
 *
 * @return int
 *   0 on success, otherwise 1.
 */
static int create_entries(void) {
  struct data_entries *entries = data_entries_create(2);
  const int status = (entries == NULL) ? 1 : 0;
  data_entries_destroy(entries);
  return status;
}

/**
 * Creates a collection without slots, which has no array.
 *
 * @return int
 *   0 on success, otherwise 1.
 */
static int create_empty_entries(void) {
  struct data_entries *entries = data_entries_create(0);
  const int status = (entries == NULL) ? 1 : 0;
  data_entries_destroy(entries);
  return status;
}

/**
 * Creates a dataset with one row, which has no collections.
 *
 * @return int
 *   0 on success, otherwise 1.
 */
static int create_dataset_with_row(void) {
  struct dataset *data = dataset_create();
  struct data_row *row = data_row_create();
  const int status = dataset_append_row(data, row);
  if (status != 0) {
    data_row_destroy(row);
  }
  dataset_destroy(data);
  return (status == 0) ? 0 : 1;
}

/**
 * Does one job with enough memory, and then with each of its allocations failing:
 * first only that one, and then all from that one on.
 *
 * @param const struct creating_job *job
 *   The job.
 * @param struct allocator_counter *counter
 *   The counter behind the allocator. It has no block now.
 *
 * @return int
 *   The number of failures.
 */
static int check_creating(const struct creating_job *job, struct allocator_counter *counter) {
  const size_t earlier_call_count = allocator_counter_calls(counter);
  const int status = job->run();
  const size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  char name[NAME_SIZE];
  snprintf(name, sizeof(name), "it asks for memory %zu times (%zu)", job->call_count, call_count);
  int failures = unit_test_report(job->name, status == 0 && call_count == job->call_count, name);
  for (size_t i = 1; i <= call_count; i++) {
    allocator_counter_fail_once(counter, i);
    const int status_of_one = job->run();
    allocator_counter_fail_from(counter, i);
    const int status_of_all = job->run();
    allocator_counter_fail_none(counter);
    const size_t block_count = allocator_counter_blocks(counter);
    const int is_reported = (status_of_one == 1 && status_of_all == 1 && block_count == 0);
    snprintf(name, sizeof(name), "it reports that request %zu fails (%d and %d, %zu blocks left)", i, status_of_one, status_of_all, block_count);
    failures += unit_test_report(job->name, is_reported, name);
  }
  return failures;
}

/**
 * Creates a dataset of one row: the input 12, and the output 7.
 *
 * @return struct dataset*
 *   The dataset, or NULL when the memory is missing.
 */
static struct dataset *create_numbers(void) {
  struct dataset *data = dataset_create();
  struct data_row *row = data_row_create();
  if (dataset_append_row(data, row) != 0) {
    data_row_destroy(row);
    dataset_destroy(data);
    return NULL;
  }
  row->inputs = data_entries_create(1);
  row->outputs = data_entries_create(1);
  if (row->inputs == NULL || row->outputs == NULL) {
    dataset_destroy(data);
    return NULL;
  }
  row->inputs->entries[0] = data_entry_create_int(12);
  row->outputs->entries[0] = data_entry_create_int(7);
  return data;
}

/**
 * Encodes a dataset of texts with the ten digits as the tokens.
 *
 * @param const struct dataset *texts
 *   The dataset.
 *
 * @return struct dataset*
 *   What dataset_int_encode() returns.
 */
static struct dataset *encode_texts(const struct dataset *texts) {
  return dataset_int_encode(texts, "0123456789", 10);
}

/**
 * Encodes a dataset of digits as vectors.
 *
 * @param const struct dataset *digits
 *   The dataset.
 *
 * @return struct dataset*
 *   What dataset_one_hot_encode() returns.
 */
static struct dataset *encode_digits(const struct dataset *digits) {
  return dataset_one_hot_encode(digits, 10);
}

/**
 * Encodes one dataset with enough memory, and then with each allocation failing:
 * first only that one, and then all from that one on.
 *
 * @param const char *name
 *   The name of the encoder.
 * @param const struct dataset *raw_dataset
 *   The dataset.
 * @param struct dataset *(*encode)(const struct dataset *)
 *   The encoder.
 * @param size_t expected_call_count
 *   How often the encoder asks for memory.
 * @param struct allocator_counter *counter
 *   The counter behind the allocator. It has the blocks of the raw dataset now.
 *
 * @return int
 *   The number of failures.
 */
static int check_encoding(const char *name, const struct dataset *raw_dataset, struct dataset *(*encode)(const struct dataset *), size_t expected_call_count, struct allocator_counter *counter) {
  const size_t earlier_block_count = allocator_counter_blocks(counter);
  const size_t earlier_call_count = allocator_counter_calls(counter);
  struct dataset *encoded_dataset = encode(raw_dataset);
  const size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
  char check_name[NAME_SIZE];
  snprintf(check_name, sizeof(check_name), "it asks for memory %zu times (%zu)", expected_call_count, call_count);
  int failures = unit_test_report(name, encoded_dataset != NULL && call_count == expected_call_count, check_name);
  dataset_destroy(encoded_dataset);
  // An even round lets one allocation fail, and an odd one all that follow too.
  for (size_t i = 0; i < 2 * call_count; i++) {
    if (i % 2 == 0) {
      allocator_counter_fail_once(counter, i / 2 + 1);
    } else {
      allocator_counter_fail_from(counter, i / 2 + 1);
    }
    errno = 0;
    encoded_dataset = encode(raw_dataset);
    const int reason = errno;
    allocator_counter_fail_none(counter);
    const size_t block_count = allocator_counter_blocks(counter);
    const int is_reported = (encoded_dataset == NULL && reason == ENOMEM && block_count == earlier_block_count);
    const char *extent = (i % 2 == 0) ? "alone" : "and all after it";
    snprintf(check_name, sizeof(check_name), "it reports that request %zu fails, %s (reason %d, %zu blocks instead of %zu)", i / 2 + 1, extent, reason, block_count, earlier_block_count);
    failures += unit_test_report(name, is_reported, check_name);
    dataset_destroy(encoded_dataset);
  }
  return failures;
}

/**
 * Checks the three encoders, each with the result of the one before it.
 *
 * @param struct allocator_counter *counter
 *   The counter behind the allocator. It has no block now.
 *
 * @return int
 *   The number of failures.
 */
static int check_encoders(struct allocator_counter *counter) {
  struct dataset *numbers = create_numbers();
  struct dataset *texts = dataset_string_encode(numbers);
  struct dataset *digits = encode_texts(texts);
  int failures = check_encoding("dataset_string_encode()", numbers, dataset_string_encode, 16, counter);
  failures += check_encoding("dataset_int_encode()", texts, encode_texts, 18, counter);
  failures += check_encoding("dataset_one_hot_encode()", digits, encode_digits, 23, counter);
  // A row of two empty collections.
  struct dataset *empty_row = create_numbers();
  if (empty_row != NULL) {
    data_entries_destroy(empty_row->iterator->inputs);
    data_entries_destroy(empty_row->iterator->outputs);
    empty_row->iterator->inputs = data_entries_create(0);
    empty_row->iterator->outputs = data_entries_create(0);
  }
  failures += check_encoding("dataset_string_encode() of empty collections", empty_row, dataset_string_encode, 4, counter);
  dataset_destroy(empty_row);
  dataset_destroy(digits);
  dataset_destroy(texts);
  dataset_destroy(numbers);
  return failures;
}

/**
 * Checks that a negative size is refused before the first call for memory.
 *
 * As a size_t, a negative size would be huge, and only the missing memory would
 * refuse it.
 *
 * @param struct allocator_counter *counter
 *   The counter behind the allocator.
 *
 * @return int
 *   The number of failures.
 */
static int check_negative_sizes(struct allocator_counter *counter) {
  const int sizes[] = {-1, INT_MIN};
  int failures = 0;
  for (size_t i = 0; i < sizeof(sizes) / sizeof(sizes[0]); i++) {
    const size_t earlier_call_count = allocator_counter_calls(counter);
    struct data_entries *entries = data_entries_create(sizes[i]);
    const size_t call_count = allocator_counter_calls(counter) - earlier_call_count;
    const int is_right = (entries == NULL && call_count == 0);
    char name[NAME_SIZE];
    snprintf(name, sizeof(name), "%d is refused before the first call for memory (%zu)", sizes[i], call_count);
    failures += unit_test_report("data_entries_create()", is_right, name);
    data_entries_destroy(entries);
  }
  return failures;
}

/** {@inheritdoc} */
int run_allocation_unit_tests(struct allocator_counter *counter) {
  const struct creating_job jobs[] = {
    {"data_entry_create_int()", create_entry, 2},
    {"data_entries_create(2)", create_entries, 2},
    {"data_entries_create(0)", create_empty_entries, 1},
    {"dataset_create() and data_row_create()", create_dataset_with_row, 2}
  };
  int failures = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failures += check_creating(&jobs[i], counter);
  }
  failures += check_encoders(counter);
  failures += check_negative_sizes(counter);
  return (failures == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
