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
 * @brief The tests of a program's own encoder.
 */

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <test.h>
#include "../include/dataset.h"
#include "encode_unit_tests.h"
#include "notation.h"

/**
 * The room for the list of calls.
 */
#define CALLS_SIZE 64

/**
 * How often each thread encodes the same numbers.
 */
#define ROUND_COUNT 200

/**
 * What the test's encoder remembers between two calls.
 */
struct repeater {

  /**
   * What is added to each number.
   *
   * @var int step.
   */
  int step;

  /**
   * The numbers that it got, each with a space behind it; an empty place is _.
   *
   * @var char calls[CALLS_SIZE].
   */
  char calls[CALLS_SIZE];
};

/**
 * Repeat a number as often as it says, each time larger by the step: with a step of 10, 3 becomes
 * 13, 23 and 33. An empty place becomes nothing.
 *
 * @param const struct data_entry *entry
 *   The entry with the number, or NULL.
 * @param struct data_entries *encoded
 *   The collection that gets the numbers.
 * @param void *context
 *   The struct repeater.
 *
 * @return int
 *   0 on success; 1 without memory.
 */
static int repeat(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  struct repeater *repeater = context;
  const int *number = data_entry_int(entry);
  size_t length = strlen(repeater->calls);
  char *rest = repeater->calls + length;
  if (number == NULL) {
    (void)snprintf(rest, CALLS_SIZE - length, "_ "); // The room is enough for each test, here and below.
    return 0;
  }
  (void)snprintf(rest, CALLS_SIZE - length, "%d ", *number);
  for (int i = 0; i < *number; i++) {
    struct data_entry *copy = data_entry_create_int(*number + (i + 1) * repeater->step);
    if (data_entries_add(encoded, copy) != 0) {
      return 1;
    }
  }
  return 0;
}

/**
 * Check what an encoder gets, and where its entries go.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_calls(void) {
  struct dataset *raw = notation_make("3 0>1;_ 2>;>4");
  struct repeater repeater = {.step = 10, .calls = ""};
  struct dataset *encoded = dataset_encode(raw, repeat, &repeater);
  int failure_count = notation_check("the entries of each call, one after the other", encoded, "13 23 33>11;12 22>;>14 24 34 44");
  failure_count += unit_test_text("the inputs come first, row by row", repeater.calls, "3 0 1 _ 2 4 ");
  failure_count += notation_check("the raw dataset stays", raw, "3 0>1;_ 2>;>4");
  dataset_destroy(encoded);
  dataset_destroy(raw);
  return failure_count;
}

/**
 * Refuse every entry, with another status than 1.
 *
 * @param const struct data_entry *entry
 *   Not used.
 * @param struct data_entries *encoded
 *   Not used.
 * @param void *context
 *   The reason, a const int *, which goes to errno. 0 leaves errno as it is.
 *
 * @return int
 *   -1.
 */
static int refuse(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  (void)entry;
  (void)encoded;
  const int *reason = context;
  if (*reason != 0) {
    errno = *reason;
  }
  return -1;
}

/**
 * Encode two rows, the first one with two inputs, with an encoder that has to fail, and check the
 * reason.
 *
 * @param const char *name
 *   Which check it is.
 * @param data_entry_encode_function encode_entry
 *   The encoder, or NULL.
 * @param void *context
 *   What it gets.
 * @param int expected_reason
 *   The reason that is expected.
 *
 * @return int
 *   The number of checks that failed: 0 or 1.
 */
static int check_failure(const char *name, data_entry_encode_function encode_entry, void *context, int expected_reason) {
  struct dataset *raw = notation_make("1 2>3;4>5");

  // An older reason, which has to go.
  errno = EXDEV;
  struct dataset *encoded = dataset_encode(raw, encode_entry, context);
  int reason = errno;
  int is_right = raw != NULL && encoded == NULL && reason == expected_reason;
  dataset_destroy(encoded);
  dataset_destroy(raw);
  return unit_test_report("dataset_encode()", is_right, name);
}

/**
 * Check the reasons that a caller gets.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_reasons(void) {
  int own_reason = EDOM;
  int no_reason = 0;
  int failure_count = check_failure("the encoder leaves a reason", refuse, &own_reason, EDOM);
  failure_count += check_failure("the encoder leaves none", refuse, &no_reason, EINVAL);
  failure_count += check_failure("there is no encoder", NULL, NULL, EINVAL);
  errno = 0;
  struct dataset *encoded = dataset_encode(NULL, refuse, &own_reason);
  int reason = errno;
  dataset_destroy(encoded);
  return failure_count + unit_test_report("dataset_encode()", encoded == NULL && reason == EINVAL, "there is no dataset");
}

/**
 * Leave another reason in errno, as a function can that destroys a value.
 *
 * @param void *value
 *   Not used.
 */
static void destroy_with_error(void *value) {
  (void)value;
  errno = EIO;
}

/**
 * Add an entry whose end changes errno. When the calls are used up, refuse with this entry already
 * in the row.
 *
 * @param const struct data_entry *entry
 *   Not used.
 * @param struct data_entries *encoded
 *   The collection that gets the entry.
 * @param void *context
 *   How many calls are left before it refuses, an int *.
 *
 * @return int
 *   0 on success; 1 with EDOM in errno when no call is left.
 */
static int encode_until_refusal(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  (void)entry;
  int *calls_left = context;
  struct data_entry *noisy_entry = data_entry_create(context, destroy_with_error);
  if (data_entries_add(encoded, noisy_entry) != 0) {
    return 1;
  }
  if (*calls_left == 0) {
    errno = EDOM;
    return 1;
  }
  (*calls_left)--;
  return 0;
}

/**
 * Check that the reason outlives everything that is destroyed after it: what the call itself has
 * added, the input before it, the inputs of the same row, and the row before it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_kept_reason(void) {
  int calls_left = 0;
  int failure_count = check_failure("the reason stays when an entry of the same call is destroyed", encode_until_refusal, &calls_left, EDOM);
  calls_left = 1;
  failure_count += check_failure("the reason stays when an earlier input is destroyed", encode_until_refusal, &calls_left, EDOM);
  calls_left = 2;
  failure_count += check_failure("the reason stays when the inputs of the row are destroyed", encode_until_refusal, &calls_left, EDOM);
  calls_left = 3;
  failure_count += check_failure("the reason stays when an earlier row is destroyed", encode_until_refusal, &calls_left, EDOM);
  calls_left = 4;
  struct dataset *raw = notation_make("1>2;3>4");
  struct dataset *encoded = dataset_encode(raw, encode_until_refusal, &calls_left);
  failure_count += notation_check("nothing is refused while calls are left", encoded, "#>#;#>#");
  dataset_destroy(encoded);
  dataset_destroy(raw);
  return failure_count;
}

/**
 * Leave a number in errno with a success the first time, and refuse without a reason then.
 *
 * @param const struct data_entry *entry
 *   Not used.
 * @param struct data_entries *encoded
 *   Not used: the entry becomes nothing.
 * @param void *context
 *   How often it was called, an int *.
 *
 * @return int
 *   0 for the first call, then 1.
 */
static int refuse_later(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  (void)entry;
  (void)encoded;
  int *call_count = context;
  (*call_count)++;
  if (*call_count > 1) {
    return 1;
  }
  errno = EIO;
  return 0;
}

/**
 * Check that what an earlier call left in errno isn't the reason of a later one.
 *
 * @return int
 *   The number of checks that failed: 0 or 1.
 */
static int check_older_reason(void) {
  int call_count = 0;
  return check_failure("a call without a reason, after one that left a number in errno", refuse_later, &call_count, EINVAL);
}

/**
 * Add the entry that the context has, for each entry again.
 *
 * @param const struct data_entry *entry
 *   Not used.
 * @param struct data_entries *encoded
 *   The collection.
 * @param void *context
 *   The entry.
 *
 * @return int
 *   What data_entries_add() gives.
 */
static int add_again(const struct data_entry *entry, struct data_entries *encoded, void *context) {
  (void)entry;
  return data_entries_add(encoded, context);
}

/**
 * Check an encoder that adds one entry twice. The memory of each group is counted, so an entry that
 * is destroyed twice, or never, is noticed.
 *
 * @return int
 *   The number of checks that failed: 0 or 1.
 */
static int check_taken_entry(void) {
  struct data_entry *entry = data_entry_create_int(7);
  return check_failure("the encoder adds one entry twice", add_again, entry, EINVAL);
}

/**
 * Check that a success leaves errno as it was, with an encoder that changes it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_success(void) {
  static const char *const notations[] = {"1>", ">", ""};
  static const char *const names[] = {"errno stays after a success", "errno stays without an entry", "errno stays without a row"};
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(notations) / sizeof(notations[0]); i++) {
    struct dataset *raw = notation_make(notations[i]);
    int call_count = 0;
    errno = EXDEV;
    struct dataset *encoded = dataset_encode(raw, refuse_later, &call_count);
    int reason = errno;
    int is_right = encoded != NULL && reason == EXDEV;
    dataset_destroy(encoded);
    dataset_destroy(raw);
    failure_count += unit_test_report("dataset_encode()", is_right, names[i]);
  }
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
 * Encode the numbers in all three steps, again and again.
 *
 * @param void *argument
 *   The struct encoding_thread.
 *
 * @return int
 *   0 when each round gives the same; otherwise 1.
 */
static int encode_in_thread(void *argument) {
  struct encoding_thread *thread = argument;
  int wrong_count = 0;
  for (int i = 0; i < ROUND_COUNT; i++) {
    struct dataset *texts = dataset_numbers_to_texts(thread->numbers);
    struct dataset *tokens = dataset_texts_to_tokens(texts, "012", 3);
    struct dataset *vectors = dataset_tokens_to_vectors(tokens, 3);
    char text[NOTATION_SIZE];
    notation_write(vectors, text);
    if (i == 0) {
      notation_write(vectors, thread->text);
    }
    wrong_count += (strcmp(text, thread->text) != 0);
    dataset_destroy(vectors);
    dataset_destroy(tokens);
    dataset_destroy(texts);
  }
  return (wrong_count == 0) ? 0 : 1;
}

/**
 * Check that two threads can encode one dataset at the same time.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_threads(void) {
  struct dataset *numbers = notation_make("12 0>2;>10");
  struct encoding_thread first = {.numbers = numbers, .text = ""};
  struct encoding_thread second = {.numbers = numbers, .text = ""};
  void *arguments[] = {&first, &second};
  size_t failed_count = unit_test_run_threads(encode_in_thread, arguments, 2);
  int failure_count = unit_test_report("two threads encode one dataset", failed_count == 0, "each round gives the same");
  failure_count += unit_test_text("the vectors of the first thread", first.text, "[010] [001] [100]>[001];>[010] [100]");
  failure_count += unit_test_text("the vectors of the second thread", second.text, "[010] [001] [100]>[001];>[010] [100]");
  failure_count += notation_check("both threads leave the numbers", numbers, "12 0>2;>10");
  dataset_destroy(numbers);
  return failure_count;
}

/** {@inheritdoc} */
int run_encode_unit_tests(void) {
  int failure_count = check_calls();
  failure_count += check_reasons();
  failure_count += check_kept_reason();
  failure_count += check_older_reason();
  failure_count += check_taken_entry();
  failure_count += check_success();
  failure_count += check_threads();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
