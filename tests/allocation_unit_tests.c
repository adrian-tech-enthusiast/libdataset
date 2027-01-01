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

#include <stdbool.h>
#include <stddef.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <allocator_counter_failures.h>
#include <test.h>
#include "../include/dataset_encoders.h"
#include "allocation_unit_tests.h"
#include "notation.h"

/**
 * More rounds than any job has requests for memory. How many it has isn't written down: the other
 * libraries ask too, and a new version of them can ask more often.
 */
#define MOST_ROUNDS 1000

/**
 * The entries of each type that a job adds to one collection: enough for a larger block, both for
 * the entries and for their values.
 */
#define GROWING_COUNT 12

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
 * Say how a job ended that builds a dataset.
 *
 * @param enum dataset_status status
 *   The status of the last call.
 * @param const struct dataset *data
 *   The dataset.
 * @param const char *complete
 *   Its text when everything went well.
 * @param const char *refused
 *   Its text when the last call had no memory.
 *
 * @return enum allocator_job_result
 *   ALLOCATOR_JOB_DONE or ALLOCATOR_JOB_FAILED when the status and the text belong together,
 *   otherwise ALLOCATOR_JOB_WRONG.
 */
static enum allocator_job_result compare_dataset(enum dataset_status status, const struct dataset *data, const char *complete, const char *refused) {
  char text[NOTATION_SIZE];
  notation_write(data, text);
  if (status == DATASET_OK && strcmp(text, complete) == 0) {
    return ALLOCATOR_JOB_DONE;
  }
  return (status == DATASET_NO_MEMORY && strcmp(text, refused) == 0) ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
}

/**
 * Build a row without a look at any step, and add it to a dataset, which says what was missing.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result build_row(void *context) {
  (void)context;
  struct dataset *data = dataset_create();
  if (data == NULL) {
    return ALLOCATOR_JOB_FAILED;
  }
  struct data_row *row = data_row_create();
  struct data_entries *inputs = data_row_get_inputs(row);
  struct data_entries *outputs = data_row_get_outputs(row);
  data_entries_add_int(inputs, 5);
  data_entries_add_text(inputs, "ab");
  data_entries_add_vector(outputs, (double[]) {1.0, 2.0}, 2);
  data_entries_add_bytes(outputs, "#", 1);
  enum dataset_status status = dataset_add_row(data, &row);
  enum allocator_job_result result = (row == NULL) ? compare_dataset(status, data, "5 'ab'>[12] #", "") : ALLOCATOR_JOB_WRONG;
  dataset_destroy(&data);
  return result;
}

/**
 * Let a collection grow. When the memory for more is missing, it keeps what it has, and takes
 * nothing more.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result grow_collection(void *context) {
  (void)context;
  struct data_row *row = data_row_create();
  struct data_entries *inputs = data_row_get_inputs(row);
  for (int i = 0; i < GROWING_COUNT; i++) {
    data_entries_add_int(inputs, i);
    data_entries_add_text(inputs, "a text that needs two places");
  }
  size_t count = data_entries_count(inputs);
  size_t right_count = 0;
  for (size_t i = 0; i < count; i++) {
    const struct data_entry *entry = data_entries_at(inputs, i);
    const int *number = data_entry_int(entry);
    const char *text = data_entry_text(entry);
    bool is_number = number != NULL && *number == (int)(i / 2);
    bool is_text = text != NULL && strcmp(text, "a text that needs two places") == 0;
    right_count += (i % 2 == 0) ? is_number : is_text;
  }
  data_row_destroy(&row);
  if (right_count != count) {
    return ALLOCATOR_JOB_WRONG;
  }
  return (count == (size_t)GROWING_COUNT * 2) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_FAILED;
}

/**
 * Add rows with one call each until the list of the rows has to grow. A row without memory leaves
 * the others as they were, and the next one is complete again.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result add_rows(void *context) {
  (void)context;
  struct dataset *data = dataset_create();
  if (data == NULL) {
    return ALLOCATOR_JOB_FAILED;
  }
  size_t taken_count = 0;
  size_t wrong_count = 0;
  for (int i = 0; i < 20; i++) {
    enum dataset_status status = dataset_add_ints(data, (int[]) {i, 1}, 2, (int[]) {2}, 1);
    wrong_count += status != DATASET_OK && status != DATASET_NO_MEMORY;
    taken_count += (status == DATASET_OK);
    wrong_count += (dataset_count_rows(data) != taken_count);
  }
  for (size_t i = 0; i < taken_count; i++) {
    const struct data_row *row = dataset_row_at(data, i);
    const struct data_entries *inputs = data_row_view_inputs(row);
    wrong_count += (data_entries_count(inputs) != 2);
  }
  dataset_destroy(&data);
  if (wrong_count > 0) {
    return ALLOCATOR_JOB_WRONG;
  }
  return (taken_count == 20) ? ALLOCATOR_JOB_DONE : ALLOCATOR_JOB_FAILED;
}

/**
 * Add a row of texts with one call.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result add_texts(void *context) {
  (void)context;
  struct dataset *data = dataset_create();
  if (data == NULL) {
    return ALLOCATOR_JOB_FAILED;
  }
  const char *const inputs[] = {"a", "bc"};
  const char *const outputs[] = {"d"};
  enum dataset_status status = dataset_add_texts(data, inputs, 2, outputs, 1);
  enum allocator_job_result result = compare_dataset(status, data, "'a' 'bc'>'d'", "");
  dataset_destroy(&data);
  return result;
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
  struct dataset *texts = NULL;
  struct dataset *tokens = NULL;
  struct dataset *vectors = NULL;
  enum dataset_status status = dataset_numbers_to_texts(numbers, &texts);
  if (status == DATASET_OK) {
    status = dataset_texts_to_tokens(texts, "0123456789", &tokens);
  }
  if (status == DATASET_OK) {
    status = dataset_tokens_to_vectors(tokens, &vectors);
  }
  enum allocator_job_result result = compare_dataset(status, vectors, "[0100000000] [0010000000]>;>[0000000100]", "no dataset");
  dataset_destroy(&vectors);
  dataset_destroy(&tokens);
  dataset_destroy(&texts);
  return result;
}

/**
 * Turn a text into a matrix, and the matrix into a text.
 *
 * @param void *context
 *   Not used.
 *
 * @return enum allocator_job_result
 *   How the job ended.
 */
static enum allocator_job_result turn_text(void *context) {
  (void)context;
  struct matrix *vectors = NULL;
  char *text = NULL;
  enum dataset_status status = dataset_encode_text("cab", "abc", &vectors);
  if (status == DATASET_OK) {
    status = dataset_decode_text(vectors, "abc", &text);
  }
  bool is_complete = status == DATASET_OK && text != NULL && strcmp(text, "cab") == 0;
  bool is_refused = status == DATASET_NO_MEMORY && text == NULL;
  allocator_free(text);
  matrix_destroy(&vectors);
  if (is_complete) {
    return ALLOCATOR_JOB_DONE;
  }
  return is_refused ? ALLOCATOR_JOB_FAILED : ALLOCATOR_JOB_WRONG;
}

/** {@inheritdoc} */
size_t run_allocation_unit_tests(void) {
  static const struct memory_job jobs[] = {
    {.name = "a row with an entry of each type", .run = build_row},
    {.name = "a collection that grows", .run = grow_collection},
    {.name = "20 rows of integers", .run = add_rows},
    {.name = "a row of texts", .run = add_texts},
    {.name = "all three steps", .run = encode_numbers},
    {.name = "a text as a matrix, and back", .run = turn_text},
  };
  struct allocator_counter *counter = allocator_counter_of_program();
  struct dataset *numbers = notation_make("12>;>7");
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(jobs) / sizeof(jobs[0]); i++) {
    const struct allocator_counter_job counted_job = {.run = jobs[i].run, .context = numbers, .most_rounds = MOST_ROUNDS};
    struct allocator_counter_result result = allocator_counter_fail_both_ways(counter, &counted_job);
    failure_count += unit_test_report(jobs[i].name, result.text, result.is_right);
  }
  dataset_destroy(&numbers);
  return failure_count;
}
