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
 * @brief The tests of the three encoders.
 */

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <allocator_counter.h>
#include <test.h>
#include "../include/dataset.h"
#include "encoders_unit_tests.h"
#include "notation.h"

/**
 * The room for the name of a check, with its zero byte.
 */
#define NAME_SIZE 128

/**
 * The encoders.
 */
enum encoder {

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
 * A dataset, and what an encoder makes of it.
 */
struct encoder_case {

  /**
   * What the dataset shows.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The encoder.
   *
   * @var enum encoder encoder.
   */
  enum encoder encoder;

  /**
   * The dataset, as notation_make() takes it; NULL for none.
   *
   * @var const char *raw.
   */
  const char *raw;

  /**
   * The alphabet, for the encoder that takes one.
   *
   * @var const char *alphabet.
   */
  const char *alphabet;

  /**
   * The size of the alphabet, for the encoders that take one.
   *
   * @var int alphabet_size.
   */
  int alphabet_size;

  /**
   * The new dataset, as notation_write() writes it; NULL when the encoder refuses the call.
   *
   * @var const char *expected.
   */
  const char *expected;

  /**
   * 1 when the arguments themselves are refused, which happens before the first request for
   * memory; 0 when an entry is.
   *
   * @var int has_wrong_arguments.
   */
  int has_wrong_arguments;
};

/**
 * What the encoders take.
 */
static const struct encoder_case encoded_cases[] = {
  {.name = "numbers", .encoder = NUMBERS_TO_TEXTS, .raw = "12 30>42;-7>0", .expected = "'12' '30'>'42';'-7'>'0'"},
  {.name = "the largest and the smallest integer", .encoder = NUMBERS_TO_TEXTS, .raw = "2147483647>-2147483648", .expected = "'2147483647'>'-2147483648'"},
  {.name = "numbers without inputs, and without outputs", .encoder = NUMBERS_TO_TEXTS, .raw = ">1;2>;>", .expected = ">'1';'2'>;>"},
  {.name = "no rows of numbers", .encoder = NUMBERS_TO_TEXTS, .raw = "", .expected = ""},
  {.name = "texts", .encoder = TEXTS_TO_TOKENS, .raw = "'12' '30'>'42';'7'>'0'", .alphabet = "0123456789", .alphabet_size = 10, .expected = "1 2 3 0>4 2;7>0"},
  {.name = "an empty text between two others", .encoder = TEXTS_TO_TOKENS, .raw = "'b' '' 'a'>''", .alphabet = "ab", .alphabet_size = 2, .expected = "1 0>"},
  {.name = "a character that stands in the alphabet twice", .encoder = TEXTS_TO_TOKENS, .raw = "'cab'>'c'", .alphabet = "abab?c", .alphabet_size = 6, .expected = "5 0 1>5"},
  {.name = "an alphabet of one character", .encoder = TEXTS_TO_TOKENS, .raw = "'aa'>'a'", .alphabet = "a", .alphabet_size = 1, .expected = "0 0>0"},
  {.name = "only a part of an alphabet", .encoder = TEXTS_TO_TOKENS, .raw = "'ba'>", .alphabet = "abc", .alphabet_size = 2, .expected = "1 0>"},
  {.name = "the two bytes of an accented letter", .encoder = TEXTS_TO_TOKENS, .raw = "'\xC3\xA9'>", .alphabet = "a\xA9\xC3", .alphabet_size = 3, .expected = "2 1>"},
  {.name = "no rows of texts", .encoder = TEXTS_TO_TOKENS, .raw = "", .alphabet = "a", .alphabet_size = 1, .expected = ""},
  {.name = "tokens", .encoder = TOKENS_TO_VECTORS, .raw = "0 2>1;1>0 2", .alphabet_size = 3, .expected = "[100] [001]>[010];[010]>[100] [001]"},
  {.name = "the only token", .encoder = TOKENS_TO_VECTORS, .raw = "0>0", .alphabet_size = 1, .expected = "[1]>[1]"},
  {.name = "no rows of tokens", .encoder = TOKENS_TO_VECTORS, .raw = "", .alphabet_size = 1, .expected = ""},
};

/**
 * What the encoders refuse.
 */
static const struct encoder_case refused_cases[] = {
  {.name = "no numbers", .encoder = NUMBERS_TO_TEXTS, .raw = NULL, .has_wrong_arguments = 1},
  {.name = "a text among numbers", .encoder = NUMBERS_TO_TEXTS, .raw = "1 '2'>3"},
  {.name = "a vector as an output of numbers", .encoder = NUMBERS_TO_TEXTS, .raw = "1>[10]"},
  {.name = "a value of the test's own among numbers", .encoder = NUMBERS_TO_TEXTS, .raw = "1>2;3>#"},
  {.name = "an empty place among numbers", .encoder = NUMBERS_TO_TEXTS, .raw = "1 _>2"},
  {.name = "no texts", .encoder = TEXTS_TO_TOKENS, .raw = NULL, .alphabet = "ab", .alphabet_size = 2, .has_wrong_arguments = 1},
  {.name = "a number among texts", .encoder = TEXTS_TO_TOKENS, .raw = "'a'>825307441", .alphabet = "ab", .alphabet_size = 2},
  {.name = "an empty place among texts", .encoder = TEXTS_TO_TOKENS, .raw = "'a'>_", .alphabet = "ab", .alphabet_size = 2},
  {.name = "a character outside of the alphabet", .encoder = TEXTS_TO_TOKENS, .raw = "'a'>'b';'abc'>'a'", .alphabet = "ab", .alphabet_size = 2},
  {.name = "a character behind the size of the alphabet", .encoder = TEXTS_TO_TOKENS, .raw = "'c'>", .alphabet = "abc", .alphabet_size = 2},
  {.name = "no alphabet, and no rows", .encoder = TEXTS_TO_TOKENS, .raw = "", .alphabet = NULL, .alphabet_size = 2, .has_wrong_arguments = 1},
  {.name = "an alphabet of 0 characters, and no rows", .encoder = TEXTS_TO_TOKENS, .raw = "", .alphabet = "ab", .alphabet_size = 0, .has_wrong_arguments = 1},
  {.name = "an alphabet of -1 characters, and no rows", .encoder = TEXTS_TO_TOKENS, .raw = "", .alphabet = "ab", .alphabet_size = -1, .has_wrong_arguments = 1},
  {.name = "a size that counts the end of the alphabet", .encoder = TEXTS_TO_TOKENS, .raw = "'a'>", .alphabet = "ab", .alphabet_size = 3, .has_wrong_arguments = 1},
  {.name = "a size far behind the end of the alphabet", .encoder = TEXTS_TO_TOKENS, .raw = "'a'>", .alphabet = "ab", .alphabet_size = 2000000000, .has_wrong_arguments = 1},
  {.name = "no tokens", .encoder = TOKENS_TO_VECTORS, .raw = NULL, .alphabet_size = 2, .has_wrong_arguments = 1},
  {.name = "a text among tokens", .encoder = TOKENS_TO_VECTORS, .raw = "1>'1'", .alphabet_size = 2},
  {.name = "an empty place among tokens", .encoder = TOKENS_TO_VECTORS, .raw = "_>1", .alphabet_size = 2},
  {.name = "a token of -1", .encoder = TOKENS_TO_VECTORS, .raw = "0>-1", .alphabet_size = 2},
  {.name = "a token as large as the alphabet", .encoder = TOKENS_TO_VECTORS, .raw = "1>0;0 2>1", .alphabet_size = 2},
  {.name = "vectors of 0 values, and no rows", .encoder = TOKENS_TO_VECTORS, .raw = "", .alphabet_size = 0, .has_wrong_arguments = 1},
  {.name = "vectors of -1 values, and no rows", .encoder = TOKENS_TO_VECTORS, .raw = "", .alphabet_size = -1, .has_wrong_arguments = 1},
};

/**
 * Encode a dataset with the encoder of a case.
 *
 * @param const struct encoder_case *test
 *   The case.
 * @param const struct dataset *raw
 *   The dataset, or NULL.
 *
 * @return struct dataset*
 *   What the encoder gives.
 */
static struct dataset* encode(const struct encoder_case *test, const struct dataset *raw) {
  if (test->encoder == NUMBERS_TO_TEXTS) {
    return dataset_numbers_to_texts(raw);
  }
  if (test->encoder == TEXTS_TO_TOKENS) {
    return dataset_texts_to_tokens(raw, test->alphabet, test->alphabet_size);
  }
  return dataset_tokens_to_vectors(raw, test->alphabet_size);
}

/**
 * Check a dataset that is encoded.
 *
 * @param const struct encoder_case *test
 *   The case.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_encoded(const struct encoder_case *test) {
  struct dataset *raw = notation_make(test->raw);
  struct dataset *encoded = encode(test, raw);
  int failure_count = notation_check(test->name, encoded, test->expected);
  char name[NAME_SIZE];
  (void)snprintf(name, sizeof(name), "%s: the raw dataset stays", test->name); // Each name fits.
  failure_count += notation_check(name, raw, test->raw);
  dataset_destroy(encoded);
  dataset_destroy(raw);
  return failure_count;
}

/**
 * Check a call that is refused.
 *
 * @param const struct encoder_case *test
 *   The case.
 *
 * @return int
 *   The number of checks that failed: 0 or 1.
 */
static int check_refused(const struct encoder_case *test) {
  struct dataset *raw = (test->raw == NULL) ? NULL : notation_make(test->raw);
  const struct allocator_counter *counter = allocator_counter_of_program();
  size_t earlier_count = allocator_counter_calls(counter);
  errno = 0;
  struct dataset *encoded = encode(test, raw);
  int reason = errno;
  size_t call_count = allocator_counter_calls(counter);
  int is_made = test->raw == NULL || raw != NULL;
  int is_refused = encoded == NULL && reason == EINVAL;
  int is_in_time = test->has_wrong_arguments == 0 || call_count == earlier_count;
  dataset_destroy(encoded);
  dataset_destroy(raw);
  return unit_test_report("an encoder refuses", is_made != 0 && is_refused != 0 && is_in_time != 0, test->name);
}

/** {@inheritdoc} */
int run_encoders_unit_tests(void) {
  int failure_count = 0;
  for (size_t i = 0; i < sizeof(encoded_cases) / sizeof(encoded_cases[0]); i++) {
    failure_count += check_encoded(&encoded_cases[i]);
  }
  for (size_t i = 0; i < sizeof(refused_cases) / sizeof(refused_cases[0]); i++) {
    failure_count += check_refused(&refused_cases[i]);
  }
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
