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
 * @file allocation_unit_tests.c
 * @brief The tests in which memory is missing.
 */

#include <errno.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>
#include <allocator_counter.h>
#include <matrixmath.h>
#include <test.h>
#include "../include/dataset.h"
#include "allocation_unit_tests.h"
#include "counted_value.h"
#include "notation.h"

/**
 * More rounds than any job has requests for memory. How many it has isn't written down: the other
 * libraries ask too, and a new version of them can ask more often.
 */
#define MOST_ROUNDS 1000

/**
 * A job that asks for memory.
 */
struct memory_job {

  /**
   * What the job does.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * Does the job, and destroys everything.
   *
   * @var allocator_job_function run.
   */
  allocator_job_function run;
};

/**
 * Say how a job ended that creates one thing.
 *
 * @param int is_created
 *   1 when it was created, otherwise 0.
 *
 * @return enum allocator_job_result
 *   The result.
 */
static enum allocator_job_result give_result(int is_created) {
  return (is_created != 0) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_FAILED;
}

/**
 * Create an entry of each kind that brings its value.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result create_entries(void *context) {
  (void)context;
  struct vector *vector = vector_create(3);
  struct data_entry *vector_entry = data_entry_create_vector(vector);
  struct data_entry *int_entry = data_entry_create_int(7);
  struct data_entry *text_entry = data_entry_create_text("abc");
  int is_created = vector_entry != NULL && int_entry != NULL && text_entry != NULL;
  data_entry_destroy(vector_entry);
  data_entry_destroy(int_entry);
  data_entry_destroy(text_entry);
  return give_result(is_created);
}

/**
 * Create an entry over a value that counts its end: also without an entry, it comes once.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result create_own_entry(void *context) {
  (void)context;
  int destroyed_count = 0;
  struct data_entry *entry = counted_value_create(&destroyed_count);
  int is_created = (entry != NULL);
  data_entry_destroy(entry);
  return (destroyed_count == 1) ? give_result(is_created) : ALLOCATOR_JOB_WRONG;
}

/**
 * Create a row, and add it to a dataset.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result add_row(void *context) {
  (void)context;
  struct dataset *data = dataset_create();
  struct data_row *row = data_row_create(2, 1);
  int status = dataset_add_row(data, row);
  dataset_destroy(data);
  return give_result(status == 0);
}

/**
 * Add entries to a collection until its array has to get larger. What is refused leaves the
 * collection as it was, and says that the memory was missing.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result grow_collection(void *context) {
  (void)context;
  struct data_row *row = data_row_create(1, 0);
  struct data_entries *inputs = data_row_inputs(row);
  int first_size = data_entries_size(inputs);
  int added_count = 0;
  int wrong_count = 0;
  for (int i = 0; i < 4 && row != NULL; i++) {
    struct data_entry *entry = data_entry_create_int(i);
    errno = 0;
    int is_added = (data_entries_add(inputs, entry) == 0);
    int reason = errno;
    wrong_count += (is_added == 0 && reason != ENOMEM);
    added_count += is_added;
  }
  wrong_count += (data_entries_size(inputs) != first_size + added_count);
  data_row_destroy(row);
  return (wrong_count == 0) ? give_result(added_count == 4) : ALLOCATOR_JOB_WRONG;
}

/**
 * Encode numbers in all three steps.
 *
 * @param void *context
 *   The numbers, a const struct dataset *.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result encode_numbers(void *context) {
  const struct dataset *numbers = context;
  errno = 0;
  struct dataset *texts = dataset_numbers_to_texts(numbers);

  // The first step that fails says why, and each one after it refuses its NULL.
  int reason = errno;
  struct dataset *tokens = dataset_texts_to_tokens(texts, "0123456789", 10);
  reason = (texts != NULL) ? errno : reason;
  struct dataset *vectors = dataset_tokens_to_vectors(tokens, 10);
  reason = (tokens != NULL) ? errno : reason;
  char text[NOTATION_SIZE];
  notation_write(vectors, text);
  dataset_destroy(vectors);
  dataset_destroy(tokens);
  dataset_destroy(texts);
  if (vectors == NULL) {
    return (reason == ENOMEM) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
  }
  return (strcmp(text, "[0100000000] [0010000000]>;>[0000000100]") == 0) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_WRONG;
}

/**
 * Let each request of a job fail in turn: once alone, and once with all requests after it.
 *
 * @param const struct memory_job *job
 *   The job.
 * @param void *context
 *   What the job gets.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_job(const struct memory_job *job, void *context) {
  struct allocator_counter *counter = allocator_counter_of_program();
  const struct allocator_counter_job counted_job = {.run = job->run, .context = context, .most_rounds = MOST_ROUNDS};
  char text[ALLOCATOR_COUNTER_TEXT_SIZE];
  int is_right = allocator_counter_fail_both_ways(counter, &counted_job, text, sizeof(text));
  return unit_test_report(job->name, is_right, text);
}

/** {@inheritdoc} */
int run_allocation_unit_tests(void) {
  static const struct memory_job jobs[] = {
    {.name = "an entry of each kind", .run = create_entries},
    {.name = "an entry with a value of the test's own", .run = create_own_entry},
    {.name = "a collection that grows", .run = grow_collection},
    {.name = "a dataset with a row", .run = add_row},
    {.name = "all three encoders", .run = encode_numbers},
  };
  struct dataset *numbers = notation_make("12>;>7");
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    failure_count += check_job(&jobs[i], numbers);
  }
  dataset_destroy(numbers);
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
