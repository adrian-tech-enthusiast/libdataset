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
 * @file text_matrix_unit_tests.c
 * @brief The tests of a text as a matrix, and of a matrix as a text.
 */

#include <limits.h>
#include <math.h>
#include <stddef.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <matrixmath.h>
#include <test.h>
#include "../include/dataset_encoders.h"
#include "text_matrix_unit_tests.h"

/**
 * The most rows and the most columns of a case.
 */
#define MOST_PLACES 4

/**
 * A text and its matrix.
 */
struct encode_case {

  /**
   * What the text shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The text, or NULL.
   *
   * @var const char *text.
   */
  const char *text;

  /**
   * The alphabet, or NULL.
   *
   * @var const char *alphabet.
   */
  const char *alphabet;

  /**
   * The values of the matrix, row after row, for a text that is taken.
   *
   * @var double values[MOST_PLACES * MOST_PLACES].
   */
  double values[MOST_PLACES * MOST_PLACES];

  /**
   * The number of rows.
   *
   * @var size_t row_count.
   */
  size_t row_count;

  /**
   * The number of columns.
   *
   * @var size_t column_count.
   */
  size_t column_count;

  /**
   * The status.
   *
   * @var enum dataset_status status.
   */
  enum dataset_status status;
};

/**
 * Scores and their text.
 */
struct decode_case {

  /**
   * What the scores show.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The scores, row after row.
   *
   * @var double values[MOST_PLACES * MOST_PLACES].
   */
  double values[MOST_PLACES * MOST_PLACES];

  /**
   * The number of rows.
   *
   * @var size_t row_count.
   */
  size_t row_count;

  /**
   * The number of columns.
   *
   * @var size_t column_count.
   */
  size_t column_count;

  /**
   * The alphabet, or NULL.
   *
   * @var const char *alphabet.
   */
  const char *alphabet;

  /**
   * The text, or NULL for scores that are refused.
   *
   * @var const char *expected.
   */
  const char *expected;

  /**
   * The status.
   *
   * @var enum dataset_status status.
   */
  enum dataset_status status;
};

/**
 * The texts that become a matrix.
 */
static const struct encode_case taken_texts[] = {
  {.name = "a text", .text = "cab", .alphabet = "abc", .values = {0, 0, 1, 1, 0, 0, 0, 1, 0}, .row_count = 3, .column_count = 3},
  {.name = "more characters than the alphabet has", .text = "abba", .alphabet = "ab", .values = {1, 0, 0, 1, 0, 1, 1, 0}, .row_count = 4, .column_count = 2},
  {.name = "one character of a longer alphabet", .text = "z", .alphabet = "xyz?", .values = {0, 0, 1, 0}, .row_count = 1, .column_count = 4},
  {.name = "the only character of an alphabet", .text = "a", .alphabet = "a", .values = {1}, .row_count = 1, .column_count = 1},
  {.name = "the two bytes of an accented letter in a text", .text = "\xC3\xA9", .alphabet = "\xA9\xC3", .values = {0, 1, 1, 0}, .row_count = 2, .column_count = 2},
};

/**
 * The texts that are refused.
 */
static const struct encode_case refused_texts[] = {
  {.name = "a text that is NULL", .text = NULL, .alphabet = "ab", .status = DATASET_BAD_ARGUMENT},
  {.name = "a text without characters", .text = "", .alphabet = "ab", .status = DATASET_BAD_ARGUMENT},
  {.name = "a text with an alphabet that is NULL", .text = "a", .alphabet = NULL, .status = DATASET_BAD_ARGUMENT},
  {.name = "a text with an empty alphabet", .text = "a", .alphabet = "", .status = DATASET_BAD_ARGUMENT},
  {.name = "a text with a character twice in its alphabet", .text = "a", .alphabet = "aba", .status = DATASET_BAD_ARGUMENT},
  {.name = "an unknown first character", .text = "?ab", .alphabet = "ab", .status = DATASET_NOT_IN_ALPHABET},
  {.name = "an unknown last character", .text = "ab?", .alphabet = "ab", .status = DATASET_NOT_IN_ALPHABET},
};

/**
 * The scores that become a text, and the ones that are refused.
 */
static const struct decode_case decode_cases[] = {
  {.name = "scores of a model", .values = {0.1, 0.7, 0.2, 0.5, 0.25, 0.25, 0, 0.25, 0.75}, .row_count = 3, .column_count = 3, .alphabet = "abc", .expected = "bac"},
  {.name = "scores below 0", .values = {-3, -1, -2, -5, -6, -7}, .row_count = 2, .column_count = 3, .alphabet = "abc", .expected = "ba"},
  {.name = "equal scores", .values = {0.5, 0.5, 0, 0, 0.5, 0.5}, .row_count = 2, .column_count = 3, .alphabet = "abc", .expected = "ab"},
  {.name = "scores that differ in their last bit", .values = {0.3, 0.1 + 0.2, 0.1 + 0.2, 0.3}, .row_count = 2, .column_count = 2, .alphabet = "ab", .expected = "ba"},
  {.name = "scores for the only character", .values = {-1, 0, 1}, .row_count = 3, .column_count = 1, .alphabet = "a", .expected = "aaa"},
  {.name = "scores with an alphabet that is NULL", .values = {1, 0}, .row_count = 1, .column_count = 2, .alphabet = NULL, .status = DATASET_BAD_ARGUMENT},
  {.name = "scores with a character twice in the alphabet", .values = {1, 0}, .row_count = 1, .column_count = 2, .alphabet = "aa", .status = DATASET_BAD_ARGUMENT},
  {.name = "one column for an alphabet that repeats its only character", .values = {1}, .row_count = 1, .column_count = 1, .alphabet = "aa", .status = DATASET_BAD_ARGUMENT},
  {.name = "an alphabet that is shorter than a row", .values = {1, 0, 0}, .row_count = 1, .column_count = 3, .alphabet = "ab", .status = DATASET_BAD_ARGUMENT},
  {.name = "an alphabet that is longer than a row", .values = {1, 0, 0}, .row_count = 1, .column_count = 3, .alphabet = "abcd", .status = DATASET_BAD_ARGUMENT},
  {.name = "NaN beside a larger score", .values = {0, 1, 1, NAN}, .row_count = 2, .column_count = 2, .alphabet = "ab", .status = DATASET_NOT_FINITE},
  {.name = "a row of NaN", .values = {NAN, NAN, 0, 1}, .row_count = 2, .column_count = 2, .alphabet = "ab", .status = DATASET_NOT_FINITE},
  {.name = "infinity", .values = {0, INFINITY}, .row_count = 1, .column_count = 2, .alphabet = "ab", .status = DATASET_NOT_FINITE},
  {.name = "minus infinity", .values = {0, -INFINITY}, .row_count = 1, .column_count = 2, .alphabet = "ab", .status = DATASET_NOT_FINITE},
};

/**
 * Check a text that becomes a matrix, and the same text again from this matrix.
 *
 * @param const struct encode_case *test
 *   The case.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_taken_text(const struct encode_case *test) {
  unit_test_begin_case(test->name);
  struct matrix *vectors = NULL;
  enum dataset_status status = dataset_encode_text(test->text, test->alphabet, &vectors);
  size_t failure_count = unit_test_report("dataset_encode_text()", "takes it", status == DATASET_OK);
  if (vectors != NULL) {
    failure_count += unit_test_size("the rows", vectors->row_count, test->row_count);
    failure_count += unit_test_size("the columns", vectors->column_count, test->column_count);
    size_t count = matrix_count_values(vectors);
    failure_count += unit_test_identical("the values", vectors->items, test->values, count);
  }
  char *text = NULL;
  status = dataset_decode_text(vectors, test->alphabet, &text);
  failure_count += unit_test_report("dataset_decode_text()", "takes the matrix", status == DATASET_OK);
  failure_count += unit_test_text("the text of the matrix", text, test->text);
  allocator_free(text);
  matrix_destroy(&vectors);
  unit_test_end_case();
  return failure_count;
}

/**
 * Check a text that is refused.
 *
 * @param const struct encode_case *test
 *   The case.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_text(const struct encode_case *test) {
  unit_test_begin_case(test->name);
  struct matrix *earlier = matrix_create(1, 1);

  // The place has something, which has to go.
  struct matrix *vectors = earlier;
  enum dataset_status status = dataset_encode_text(test->text, test->alphabet, &vectors);
  size_t failure_count = unit_test_report("dataset_encode_text()", "gives the right status", status == test->status);
  failure_count += unit_test_null("the matrix", vectors);
  matrix_destroy(&earlier);
  unit_test_end_case();
  return failure_count;
}

/**
 * Check what becomes of scores.
 *
 * @param const struct decode_case *test
 *   The case.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_scores(const struct decode_case *test) {
  unit_test_begin_case(test->name);
  struct matrix *scores = matrix_create_from_array(test->values, test->row_count, test->column_count);
  char earlier[] = "earlier";

  // The place has something, which has to go.
  char *text = earlier;
  enum dataset_status status = dataset_decode_text(scores, test->alphabet, &text);
  size_t failure_count = unit_test_report("dataset_decode_text()", "gives the right status", status == test->status);
  failure_count += unit_test_text("the text", text, test->expected);
  allocator_free(text);
  matrix_destroy(&scores);
  unit_test_end_case();
  return failure_count;
}

/**
 * Check the calls without a matrix, without values and without a place for the result.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_missing_arguments(void) {
  double value = 1.0;
  const struct matrix scores = {.items = &value, .row_count = 1, .column_count = 1};
  const struct matrix wrong_matrices[] = {
    {.items = NULL, .row_count = 0, .column_count = 0},
    {.items = NULL, .row_count = 1, .column_count = 1},
    {.items = &value, .row_count = 0, .column_count = 1},
  };
  const struct allocator_counter *counter = allocator_counter_of_program();
  size_t earlier_count = allocator_counter_calls(counter);
  char *text = NULL;
  size_t right_count = 0;
  for (size_t i = 0; i < sizeof(wrong_matrices) / sizeof(wrong_matrices[0]); i++) {
    right_count += (dataset_decode_text(&wrong_matrices[i], "a", &text) == DATASET_BAD_ARGUMENT);
  }
  right_count += (dataset_decode_text(NULL, "a", &text) == DATASET_BAD_ARGUMENT);
  right_count += (dataset_decode_text(&scores, "a", NULL) == DATASET_BAD_ARGUMENT);
  right_count += (dataset_encode_text("a", "a", NULL) == DATASET_BAD_ARGUMENT);
  size_t call_count = allocator_counter_calls(counter) - earlier_count;
  size_t failure_count = unit_test_size("calls for a text or a matrix that are refused", right_count, 6);
  failure_count += unit_test_size("blocks of memory for these calls", call_count, 0);
  failure_count += unit_test_null("the text of these calls", text);
  return failure_count;
}

/**
 * Check a text with every byte but the zero byte, there and back.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_all_bytes(void) {
  char alphabet[UCHAR_MAX + 1] = "";
  char text[UCHAR_MAX + 1] = "";
  for (size_t i = 0; i < UCHAR_MAX; i++) {
    alphabet[i] = (char)(unsigned char)(i + 1);
    text[i] = (char)(unsigned char)(UCHAR_MAX - i);
  }
  struct matrix *vectors = NULL;
  char *decoded = NULL;
  enum dataset_status status = dataset_encode_text(text, alphabet, &vectors);
  size_t failure_count = unit_test_report("a text with every byte", "becomes a matrix", status == DATASET_OK);
  status = dataset_decode_text(vectors, alphabet, &decoded);
  failure_count += unit_test_report("a matrix for every byte", "becomes a text", status == DATASET_OK);
  failure_count += unit_test_text("every byte comes back", decoded, text);
  allocator_free(decoded);
  matrix_destroy(&vectors);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_text_matrix_unit_tests(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(taken_texts) / sizeof(taken_texts[0]); i++) {
    failure_count += check_taken_text(&taken_texts[i]);
  }
  for (size_t i = 0; i < sizeof(refused_texts) / sizeof(refused_texts[0]); i++) {
    failure_count += check_refused_text(&refused_texts[i]);
  }
  for (size_t i = 0; i < sizeof(decode_cases) / sizeof(decode_cases[0]); i++) {
    failure_count += check_scores(&decode_cases[i]);
  }
  failure_count += check_missing_arguments();
  failure_count += check_all_bytes();
  return failure_count;
}
