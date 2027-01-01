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
 * @file encode_unit_tests.c
 * @brief The tests of dataset_encode() with functions of the test's own, and with threads.
 */

#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include <test_threads.h>
#include "../include/dataset_encoders.h"
#include "encode_unit_tests.h"
#include "notation.h"

/**
 * The room for the calls that a function notes: more than any test needs.
 */
#define CALLS_SIZE 64

/**
 * How often each thread encodes the dataset.
 */
#define ROUND_COUNT 200

/**
 * The settings of repeat(), and what it notes.
 */
struct repeater {

  /**
   * What is added to each number.
   *
   * @var int step.
   */
  int step;

  /**
   * The numbers that it got, each with a space behind it.
   *
   * @var char calls[CALLS_SIZE].
   */
  char calls[CALLS_SIZE];
};

/**
 * Add a number n times to the new row, where n is the number itself, each time larger by the step.
 *
 * @param const struct data_entry *entry
 *   The number.
 * @param struct data_entries *encoded
 *   The collection of the new row.
 * @param void *context
 *   The settings, a struct repeater *.
 *
 * @return enum dataset_status
 *   DATASET_OK, or DATASET_BAD_ARGUMENT for an entry that is no number.
 */
static enum dataset_status repeat(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  struct repeater *repeater = context;
  const int *number = data_entry_int(entry);
  if (number == NULL) {
    return DATASET_BAD_ARGUMENT;
  }
  size_t length = strlen(repeater->calls);
  (void)snprintf(repeater->calls + length, CALLS_SIZE - length, "%d ", *number); // The room is enough for each test.
  for (int i = 0; i < *number; i++) {
    data_entries_add_int(encoded, *number + (i + 1) * repeater->step);
  }
  return DATASET_OK;
}

/**
 * Check what the function gets with each call, and where its entries go.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_calls(void) {
  struct dataset *raw = notation_make("3 0>1;2>;>4;>");
  struct repeater repeater = {.step = 10, .calls = ""};
  struct dataset *encoded = NULL;
  enum dataset_status status = dataset_encode(raw, repeat, &repeater, &encoded);
  size_t failure_count = unit_test_report("dataset_encode()", "takes a function that adds no entry, one and several", status == DATASET_OK);
  failure_count += notation_check("the entries of each call, one after the other", encoded, "13 23 33>11;12 22>;>14 24 34 44;>");
  failure_count += unit_test_text("the inputs come first, row by row", repeater.calls, "3 0 1 2 4 ");
  failure_count += notation_check("the raw dataset stays", raw, "3 0>1;2>;>4;>");
  dataset_destroy(&encoded);
  dataset_destroy(&raw);
  return failure_count;
}

/**
 * What count_down() gives, and when.
 */
struct countdown {

  /**
   * How many calls end well before the first one that fails.
   *
   * @var size_t calls_left.
   */
  size_t calls_left;

  /**
   * What the call that fails gives.
   *
   * @var enum dataset_status status.
   */
  enum dataset_status status;

  /**
   * How often the function was called.
   *
   * @var size_t call_count.
   */
  size_t call_count;
};

/**
 * Add one number to the new row, and fail after some calls.
 *
 * @param const struct data_entry *entry
 *   Not used.
 * @param struct data_entries *encoded
 *   The collection of the new row.
 * @param void *context
 *   When it fails, a struct countdown *.
 *
 * @return enum dataset_status
 *   DATASET_OK, or the status of the countdown.
 */
static enum dataset_status count_down(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  (void)entry;
  struct countdown *countdown = context;
  countdown->call_count++;
  data_entries_add_int(encoded, 7);
  if (countdown->calls_left == 0) {
    return countdown->status;
  }
  countdown->calls_left--;
  return DATASET_OK;
}

/**
 * Check a function that fails at each of the calls for a dataset, with one status.
 *
 * @param enum dataset_status status
 *   What the function gives.
 * @param enum dataset_status expected
 *   What dataset_encode() has to give.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_failures(enum dataset_status status, enum dataset_status expected) {
  size_t right_count = 0;
  struct dataset *raw = notation_make("1 2>3;4>5");
  for (size_t i = 0; i < 5; i++) {
    struct countdown countdown = {.calls_left = i, .status = status, .call_count = 0};
    struct dataset *encoded = raw;
    enum dataset_status actual = dataset_encode(raw, count_down, &countdown, &encoded);
    right_count += actual == expected && encoded == NULL && countdown.call_count == i + 1;
  }
  dataset_destroy(&raw);
  return unit_test_size("calls that end the encoding at once with their status", right_count, 5);
}

/**
 * Check every status that a function can give, and numbers that are none.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_statuses(void) {
  size_t failure_count = 0;
  for (int i = DATASET_BAD_ARGUMENT; i <= DATASET_CALLBACK_FAILED; i++) {
    unit_test_begin_numbered_case("status", (size_t)i);
    failure_count += check_failures((enum dataset_status)i, (enum dataset_status)i);
    unit_test_end_case();
  }
  unit_test_begin_case("the number behind the last status");
  failure_count += check_failures((enum dataset_status)(DATASET_CALLBACK_FAILED + 1), DATASET_CALLBACK_FAILED);
  unit_test_end_case();
  unit_test_begin_case("the number -1");
  failure_count += check_failures((enum dataset_status)-1, DATASET_CALLBACK_FAILED);
  unit_test_end_case();
  return failure_count;
}

/**
 * Add a text that is NULL to the new row, and say that all is well.
 *
 * @param const struct data_entry *entry
 *   Not used.
 * @param struct data_entries *encoded
 *   The collection of the new row.
 * @param void *context
 *   Not used.
 *
 * @return enum dataset_status
 *   DATASET_OK.
 */
static enum dataset_status add_nothing_right(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  (void)entry;
  (void)context;
  data_entries_add_text(encoded, NULL);
  return DATASET_OK;
}

/**
 * Check the calls that are refused, and a function that doesn't say what went wrong.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refusals(void) {
  struct dataset *raw = notation_make("1>");
  struct dataset *encoded = raw;
  struct repeater repeater = {.step = 1, .calls = ""};
  enum dataset_status status = dataset_encode(NULL, repeat, &repeater, &encoded);
  size_t failure_count = unit_test_report("dataset_encode()", "refuses a dataset that is NULL", status == DATASET_BAD_ARGUMENT && encoded == NULL);
  encoded = raw;
  status = dataset_encode(raw, NULL, NULL, &encoded);
  failure_count += unit_test_report("dataset_encode()", "refuses a function that is NULL", status == DATASET_BAD_ARGUMENT && encoded == NULL);
  status = dataset_encode(raw, repeat, &repeater, NULL);
  failure_count += unit_test_report("dataset_encode()", "refuses a place that is NULL", status == DATASET_BAD_ARGUMENT);
  failure_count += unit_test_text("no refused call reaches the function", repeater.calls, "");
  encoded = raw;
  status = dataset_encode(raw, add_nothing_right, NULL, &encoded);
  failure_count += unit_test_report("dataset_encode()", "finds an entry that the new row could not take", status == DATASET_BAD_ARGUMENT && encoded == NULL);
  dataset_destroy(&raw);
  return failure_count;
}

/**
 * Copy the last entry that the new row has, and add the number behind it.
 *
 * @param const struct data_entry *entry
 *   The number.
 * @param struct data_entries *encoded
 *   The collection of the new row.
 * @param void *context
 *   Not used.
 *
 * @return enum dataset_status
 *   DATASET_OK.
 */
static enum dataset_status add_to_last(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  (void)context;
  const int *number = data_entry_int(entry);
  size_t count = data_entries_count(encoded);
  const struct data_entry *last_entry = data_entries_at(encoded, count - 1);
  const int *last = data_entry_int(last_entry);
  int sum = (number == NULL) ? 0 : *number;
  sum += (last == NULL) ? 0 : *last;
  data_entries_add_int(encoded, sum);
  return DATASET_OK;
}

/**
 * Check that a function can read what the calls before it have added to the same collection.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_earlier_entries(void) {
  struct dataset *raw = notation_make("1 2 3>10 20;4 5>");
  struct dataset *encoded = NULL;
  enum dataset_status status = dataset_encode(raw, add_to_last, NULL, &encoded);
  size_t failure_count = unit_test_report("dataset_encode()", "takes a function that reads the new row", status == DATASET_OK);
  failure_count += notation_check("sums so far, from the start in each collection", encoded, "1 3 6>10 30;4 9>");
  dataset_destroy(&encoded);
  dataset_destroy(&raw);
  return failure_count;
}

/**
 * Add a text to the first row, and keep its address. Each later row gets the text from there.
 *
 * @param const struct data_entry *entry
 *   Not used.
 * @param struct data_entries *encoded
 *   The collection of the new row.
 * @param void *context
 *   The address, a const char **, which is NULL before the first row.
 *
 * @return enum dataset_status
 *   DATASET_OK.
 */
static enum dataset_status keep_address(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  (void)entry;
  const char **kept_text = context;
  data_entries_add_text(encoded, (*kept_text == NULL) ? "ab" : *kept_text);
  const struct data_entry *first_entry = data_entries_at(encoded, 0);
  *kept_text = data_entry_text(first_entry);
  return DATASET_OK;
}

/**
 * Check a function that keeps the address of a text from one row to the next one. The library
 * builds all rows in the same memory, so the new row would copy the text from its own place.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_kept_address(void) {
  struct dataset *raw = notation_make("1>;2>");
  struct dataset *encoded = NULL;
  const char *kept_text = NULL;
  enum dataset_status status = dataset_encode(raw, keep_address, &kept_text, &encoded);
  size_t failure_count = unit_test_report("dataset_encode()", "refuses a text of the row before", status == DATASET_BAD_ARGUMENT && encoded == NULL);
  dataset_destroy(&encoded);
  dataset_destroy(&raw);
  return failure_count;
}

/**
 * What a thread encodes, and what it gets.
 */
struct encoding_thread {

  /**
   * The numbers, which all threads read.
   *
   * @var const struct dataset *numbers.
   */
  const struct dataset *numbers;

  /**
   * The vectors of their digits.
   *
   * @var char text[NOTATION_SIZE].
   */
  char text[NOTATION_SIZE];
};

/**
 * Encode the numbers in all three steps, many times, and compare the vectors of each round.
 *
 * @param void *context
 *   The thread, a struct encoding_thread *.
 *
 * @return size_t
 *   The number of rounds that gave something else than the first one.
 */
static size_t encode_in_thread(void *context) {
  struct encoding_thread *thread = context;
  size_t wrong_count = 0;
  for (size_t i = 0; i < ROUND_COUNT; i++) {
    struct dataset *texts = NULL;
    struct dataset *tokens = NULL;
    struct dataset *vectors = NULL;
    wrong_count += (dataset_numbers_to_texts(thread->numbers, &texts) != DATASET_OK);
    wrong_count += (dataset_texts_to_tokens(texts, "012", &tokens) != DATASET_OK);
    wrong_count += (dataset_tokens_to_vectors(tokens, &vectors) != DATASET_OK);
    char text[NOTATION_SIZE];
    notation_write(vectors, text);
    if (i == 0) {
      notation_write(vectors, thread->text);
    }
    wrong_count += (strcmp(text, thread->text) != 0);
    dataset_destroy(&vectors);
    dataset_destroy(&tokens);
    dataset_destroy(&texts);
  }
  return wrong_count;
}

/**
 * Check two threads that encode the same dataset at the same time.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_threads(void) {
  struct dataset *numbers = notation_make("12 0>2;>10");
  struct encoding_thread first = {.numbers = numbers, .text = ""};
  struct encoding_thread second = {.numbers = numbers, .text = ""};
  void *contexts[] = {&first, &second};
  size_t wrong_count = unit_test_run_threads(encode_in_thread, contexts, 2);
  size_t failure_count = unit_test_size("rounds of two threads that differ", wrong_count, 0);
  failure_count += unit_test_text("the vectors of the first thread", first.text, "[010] [001] [100]>[001];>[010] [100]");
  failure_count += unit_test_text("the vectors of the second thread", second.text, "[010] [001] [100]>[001];>[010] [100]");
  failure_count += notation_check("both threads leave the numbers", numbers, "12 0>2;>10");
  dataset_destroy(&numbers);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_encode_unit_tests(void) {
  size_t failure_count = check_calls();
  failure_count += check_statuses();
  failure_count += check_refusals();
  failure_count += check_earlier_entries();
  failure_count += check_kept_address();
  failure_count += check_threads();
  return failure_count;
}
