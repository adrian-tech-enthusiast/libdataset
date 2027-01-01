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
 * @file encoders_unit_tests.c
 * @brief The tests of the three steps from numbers to vectors.
 */

#include <limits.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <allocator_counter.h>
#include <allocator_counter_limits.h>
#include <test.h>
#include "../include/dataset_encoders.h"
#include "encoders_unit_tests.h"
#include "notation.h"

/**
 * The room for the name of a check.
 */
#define NAME_SIZE 128

/**
 * The steps.
 */
enum step {

  /**
   * dataset_numbers_to_texts().
   */
  NUMBERS_TO_TEXTS,

  /**
   * dataset_texts_to_tokens().
   */
  TEXTS_TO_TOKENS,

  /**
   * dataset_tokens_to_vectors().
   */
  TOKENS_TO_VECTORS,
};

/**
 * A dataset, and what a step makes of it.
 */
struct step_case {

  /**
   * What the dataset shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The step.
   *
   * @var enum step step.
   */
  enum step step;

  /**
   * The dataset, as notation_make() takes it; NULL for none.
   *
   * @var const char *raw.
   */
  const char *raw;

  /**
   * The alphabet, for the step that takes one.
   *
   * @var const char *alphabet.
   */
  const char *alphabet;

  /**
   * The number of classes that the dataset gets before the step; 0 when nobody says one.
   *
   * @var size_t class_count.
   */
  size_t class_count;

  /**
   * The status.
   *
   * @var enum dataset_status status.
   */
  enum dataset_status status;

  /**
   * The new dataset, as notation_write() writes it.
   *
   * @var const char *expected.
   */
  const char *expected;

  /**
   * true when the arguments themselves are refused, which happens before the first request for
   * memory; false when an entry is.
   *
   * @var bool has_wrong_arguments.
   */
  bool has_wrong_arguments;
};

/**
 * What the steps take.
 */
static const struct step_case taken_cases[] = {
  {.name = "numbers", .step = NUMBERS_TO_TEXTS, .raw = "12 30>42;-7>0", .expected = "'12' '30'>'42';'-7'>'0'"},
  {.name = "the largest and the smallest integer", .step = NUMBERS_TO_TEXTS, .raw = "2147483647>-2147483648", .expected = "'2147483647'>'-2147483648'"},
  {.name = "numbers without inputs, and without outputs", .step = NUMBERS_TO_TEXTS, .raw = ">1;2>;>", .expected = ">'1';'2'>;>"},
  {.name = "no rows of numbers", .step = NUMBERS_TO_TEXTS, .raw = "", .expected = ""},
  {.name = "texts", .step = TEXTS_TO_TOKENS, .raw = "'12' '30'>'42';'7'>'0'", .alphabet = "0123456789", .expected = "1 2 3 0>4 2;7>0"},
  {.name = "an empty text between two others", .step = TEXTS_TO_TOKENS, .raw = "'b' '' 'a'>''", .alphabet = "ab", .expected = "1 0>"},
  {.name = "a row whose texts are all empty", .step = TEXTS_TO_TOKENS, .raw = "'a'>;''>'' ''", .alphabet = "ab", .expected = "0>;>"},
  {.name = "an alphabet that isn't in the order of the letters", .step = TEXTS_TO_TOKENS, .raw = "'cab'>'c'", .alphabet = "ab?xzc", .expected = "5 0 1>5"},
  {.name = "an alphabet of one character", .step = TEXTS_TO_TOKENS, .raw = "'aa'>'a'", .alphabet = "a", .expected = "0 0>0"},
  {.name = "the two bytes of an accented letter", .step = TEXTS_TO_TOKENS, .raw = "'\xC3\xA9'>", .alphabet = "a\xA9\xC3", .expected = "2 1>"},
  {.name = "no rows of texts", .step = TEXTS_TO_TOKENS, .raw = "", .alphabet = "a", .expected = ""},
  {.name = "tokens", .step = TOKENS_TO_VECTORS, .raw = "0 2>1;1>0 2", .class_count = 3, .expected = "[100] [001]>[010];[010]>[100] [001]"},
  {.name = "the only token", .step = TOKENS_TO_VECTORS, .raw = "0>0", .class_count = 1, .expected = "[1]>[1]"},
  {.name = "no rows of tokens", .step = TOKENS_TO_VECTORS, .raw = "", .class_count = 1, .expected = ""},
};

/**
 * What the steps refuse.
 */
static const struct step_case refused_cases[] = {
  {.name = "no numbers", .step = NUMBERS_TO_TEXTS, .raw = NULL, .status = DATASET_BAD_ARGUMENT, .has_wrong_arguments = true},
  {.name = "a text among numbers", .step = NUMBERS_TO_TEXTS, .raw = "1 '2'>3", .status = DATASET_BAD_ARGUMENT},
  {.name = "a vector as an output of numbers", .step = NUMBERS_TO_TEXTS, .raw = "1>[10]", .status = DATASET_BAD_ARGUMENT},
  {.name = "a byte of the test's own among numbers", .step = NUMBERS_TO_TEXTS, .raw = "1>2;3>#", .status = DATASET_BAD_ARGUMENT},
  {.name = "no texts", .step = TEXTS_TO_TOKENS, .raw = NULL, .alphabet = "ab", .status = DATASET_BAD_ARGUMENT, .has_wrong_arguments = true},
  {.name = "a number among texts", .step = TEXTS_TO_TOKENS, .raw = "'a'>825307441", .alphabet = "ab", .status = DATASET_BAD_ARGUMENT},
  {.name = "a character outside of the alphabet", .step = TEXTS_TO_TOKENS, .raw = "'a'>'b';'abc'>'a'", .alphabet = "ab", .status = DATASET_NOT_IN_ALPHABET},
  {.name = "no alphabet, and no rows", .step = TEXTS_TO_TOKENS, .raw = "", .alphabet = NULL, .status = DATASET_BAD_ARGUMENT, .has_wrong_arguments = true},
  {.name = "an alphabet without characters, and no rows", .step = TEXTS_TO_TOKENS, .raw = "", .alphabet = "", .status = DATASET_BAD_ARGUMENT, .has_wrong_arguments = true},
  {.name = "a character that stands in the alphabet twice", .step = TEXTS_TO_TOKENS, .raw = "'cab'>'c'", .alphabet = "abab?c", .status = DATASET_BAD_ARGUMENT, .has_wrong_arguments = true},
  {.name = "the first character of the alphabet at its end again", .step = TEXTS_TO_TOKENS, .raw = "", .alphabet = "abca", .status = DATASET_BAD_ARGUMENT, .has_wrong_arguments = true},
  {.name = "no tokens", .step = TOKENS_TO_VECTORS, .raw = NULL, .status = DATASET_BAD_ARGUMENT, .has_wrong_arguments = true},
  {.name = "a text among tokens", .step = TOKENS_TO_VECTORS, .raw = "1>'1'", .class_count = 2, .status = DATASET_BAD_ARGUMENT},
  {.name = "a token of -1", .step = TOKENS_TO_VECTORS, .raw = "0>-1", .class_count = 2, .status = DATASET_NOT_IN_ALPHABET},
  {.name = "a token as large as the number of classes", .step = TOKENS_TO_VECTORS, .raw = "1>0;0 2>1", .class_count = 2, .status = DATASET_NOT_IN_ALPHABET},
  {.name = "tokens without a number of classes, and no rows", .step = TOKENS_TO_VECTORS, .raw = "", .status = DATASET_BAD_ARGUMENT, .has_wrong_arguments = true},
  {.name = "a token of -1 with one class more than an int counts", .step = TOKENS_TO_VECTORS, .raw = "-1>", .class_count = (size_t)INT_MAX + 1, .status = DATASET_NOT_IN_ALPHABET},
  {.name = "a token of -2 with SIZE_MAX classes", .step = TOKENS_TO_VECTORS, .raw = "-2>", .class_count = SIZE_MAX, .status = DATASET_NOT_IN_ALPHABET},
  {.name = "a vector of SIZE_MAX values", .step = TOKENS_TO_VECTORS, .raw = "1>", .class_count = SIZE_MAX, .status = DATASET_NO_MEMORY},
  {.name = "a vector whose bytes are more than SIZE_MAX", .step = TOKENS_TO_VECTORS, .raw = "1>", .class_count = SIZE_MAX / sizeof(double) + 2, .status = DATASET_NO_MEMORY},
};

/**
 * Do the step of a case.
 *
 * @param const struct step_case *test
 *   The case.
 * @param const struct dataset *raw
 *   The dataset, or NULL.
 * @param struct dataset **encoded_out
 *   What the step gets for its place.
 *
 * @return enum dataset_status
 *   What the step gives.
 */
static enum dataset_status run_step(const struct step_case *test, const struct dataset *raw, struct dataset **encoded_out) {
  if (test->step == NUMBERS_TO_TEXTS) {
    return dataset_numbers_to_texts(raw, encoded_out);
  }
  if (test->step == TEXTS_TO_TOKENS) {
    return dataset_texts_to_tokens(raw, test->alphabet, encoded_out);
  }
  return dataset_tokens_to_vectors(raw, encoded_out);
}

/**
 * Make the dataset of a case.
 *
 * @param const struct step_case *test
 *   The case.
 *
 * @return struct dataset*
 *   The dataset, or NULL when the case has none.
 */
static struct dataset* make_raw(const struct step_case *test) {
  struct dataset *raw = (test->raw == NULL) ? NULL : notation_make(test->raw);
  bool has_classes = (test->class_count > 0);
  if (has_classes && dataset_set_class_count(raw, test->class_count) != DATASET_OK) {
    dataset_destroy(&raw);
  }
  return raw;
}

/**
 * Check a dataset that a step takes.
 *
 * @param const struct step_case *test
 *   The case.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_taken(const struct step_case *test) {
  struct dataset *raw = make_raw(test);
  struct dataset *encoded = NULL;
  enum dataset_status status = run_step(test, raw, &encoded);
  size_t failure_count = unit_test_report(test->name, "can be encoded", status == DATASET_OK);
  failure_count += notation_check(test->name, encoded, test->expected);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%s: the raw dataset stays", test->name); // Each name fits.
  failure_count += notation_check(name, raw, test->raw);
  dataset_destroy(&encoded);
  dataset_destroy(&raw);
  return failure_count;
}

/**
 * Check a call that is refused.
 *
 * @param const struct step_case *test
 *   The case.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused(const struct step_case *test) {
  struct dataset *raw = make_raw(test);
  const struct allocator_counter *counter = allocator_counter_of_program();
  size_t earlier_count = allocator_counter_calls(counter);

  // The place has something, which has to go.
  struct dataset *encoded = raw;
  enum dataset_status status = run_step(test, raw, &encoded);
  size_t call_count = allocator_counter_calls(counter) - earlier_count;
  size_t failure_count = unit_test_report(test->name, "is refused with the right status", status == test->status);
  failure_count += unit_test_report(test->name, "gives no dataset", encoded == NULL);
  failure_count += unit_test_report(test->name, "is refused in time", !test->has_wrong_arguments || call_count == 0);
  enum dataset_status placeless_status = run_step(test, raw, NULL);
  failure_count += unit_test_report(test->name, "is refused without a place for the result", placeless_status == DATASET_BAD_ARGUMENT);
  dataset_destroy(&raw);
  return failure_count;
}

/**
 * Check each step without a place for its result: the rest of the call is right.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_missing_places(void) {
  size_t right_count = 0;
  for (size_t i = 0; i < sizeof(taken_cases) / sizeof(taken_cases[0]); i++) {
    struct dataset *raw = make_raw(&taken_cases[i]);
    right_count += (run_step(&taken_cases[i], raw, NULL) == DATASET_BAD_ARGUMENT);
    dataset_destroy(&raw);
  }
  return unit_test_size("right calls that are refused without a place for the result", right_count, sizeof(taken_cases) / sizeof(taken_cases[0]));
}

/**
 * Check the number of classes of a dataset, from a program and from an alphabet.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_class_counts(void) {
  struct dataset *texts = notation_make("'ba'>");
  struct dataset *tokens = NULL;
  enum dataset_status status = dataset_texts_to_tokens(texts, "abc", &tokens);
  size_t count = dataset_count_classes(tokens);
  size_t failure_count = unit_test_report("dataset_texts_to_tokens()", "takes the texts", status == DATASET_OK);
  failure_count += unit_test_size("tokens have as many classes as the alphabet has characters", count, 3);
  struct dataset *vectors = NULL;
  status = dataset_tokens_to_vectors(tokens, &vectors);
  failure_count += unit_test_report("dataset_tokens_to_vectors()", "takes the tokens", status == DATASET_OK);
  failure_count += notation_check("the vectors have a value for each character", vectors, "[010] [100]>");
  count = dataset_count_classes(vectors) + dataset_count_classes(texts) + dataset_count_classes(NULL);
  failure_count += unit_test_size("vectors, texts and NULL have no classes", count, 0);

  status = dataset_set_class_count(tokens, 5);
  count = dataset_count_classes(tokens);
  failure_count += unit_test_report("dataset_set_class_count()", "takes 5", status == DATASET_OK && count == 5);
  status = dataset_set_class_count(tokens, 0);
  count = dataset_count_classes(tokens);
  failure_count += unit_test_report("dataset_set_class_count()", "refuses 0, and the number stays", status == DATASET_BAD_ARGUMENT && count == 5);
  status = dataset_set_class_count(NULL, 5);
  failure_count += unit_test_report("dataset_set_class_count()", "refuses NULL", status == DATASET_BAD_ARGUMENT);
  dataset_destroy(&vectors);
  dataset_destroy(&tokens);
  dataset_destroy(&texts);
  return failure_count;
}

/**
 * Check that a right token isn't refused when there are more classes than an int counts. Its vector
 * is larger than the memory that the test gives.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_large_class_count(void) {
  struct dataset *tokens = notation_make("2147483647>");
  enum dataset_status count_status = dataset_set_class_count(tokens, (size_t)INT_MAX + 1);
  size_t failure_count = unit_test_report("dataset_set_class_count()", "takes one class more than an int counts", count_status == DATASET_OK);
  struct allocator_counter *counter = allocator_counter_of_program();
  enum allocator_status limit_status = allocator_counter_limit_block(counter, 65536);
  struct dataset *vectors = NULL;
  enum dataset_status status = dataset_tokens_to_vectors(tokens, &vectors);
  enum allocator_status free_status = allocator_counter_limit_block(counter, ALLOCATOR_NO_LIMIT);
  bool has_limit = limit_status == ALLOCATOR_OK && free_status == ALLOCATOR_OK;
  failure_count += unit_test_report("the largest block of memory", "has a limit", has_limit);
  failure_count += unit_test_report("the largest int with one class more", "is a token whose vector has no memory", status == DATASET_NO_MEMORY);
  dataset_destroy(&tokens);
  return failure_count;
}

/**
 * Check an alphabet with every byte but the zero byte, from the largest one to the smallest.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_every_byte(void) {
  char alphabet[UCHAR_MAX + 1] = "";
  for (size_t i = 0; i < UCHAR_MAX; i++) {
    alphabet[i] = (char)(unsigned char)(UCHAR_MAX - i);
  }
  const char *const texts[] = {alphabet};
  struct dataset *data = dataset_create();
  struct dataset *tokens = NULL;
  enum dataset_status status = dataset_add_texts(data, texts, 1, NULL, 0);
  size_t failure_count = unit_test_report("a text with every byte", "is taken", status == DATASET_OK);
  status = dataset_texts_to_tokens(data, alphabet, &tokens);
  failure_count += unit_test_report("an alphabet with every byte", "is taken", status == DATASET_OK);
  const struct data_row *row = dataset_row_at(tokens, 0);
  const struct data_entries *inputs = data_row_view_inputs(row);
  size_t right_count = 0;
  for (size_t i = 0; i < UCHAR_MAX; i++) {
    const struct data_entry *entry = data_entries_at(inputs, i);
    const int *token = data_entry_int(entry);
    right_count += token != NULL && *token == (int)i;
  }
  failure_count += unit_test_size("bytes that have their place as their token", right_count, UCHAR_MAX);
  dataset_destroy(&tokens);
  dataset_destroy(&data);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_encoders_unit_tests(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(taken_cases) / sizeof(taken_cases[0]); i++) {
    failure_count += check_taken(&taken_cases[i]);
  }
  for (size_t i = 0; i < sizeof(refused_cases) / sizeof(refused_cases[0]); i++) {
    failure_count += check_refused(&refused_cases[i]);
  }
  failure_count += check_missing_places();
  failure_count += check_class_counts();
  failure_count += check_large_class_count();
  failure_count += check_every_byte();
  return failure_count;
}
