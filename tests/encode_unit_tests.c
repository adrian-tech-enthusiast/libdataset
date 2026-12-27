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
 * 13, 23 and 33. An empty place becomes an empty place.
 *
 * @param const struct data_entry *entry
 *   The entry with the number, or NULL.
 * @param void *context
 *   The struct repeater.
 *
 * @return struct data_entries*
 *   The new collection, or NULL without memory.
 */
static struct data_entries *repeat(const struct data_entry *entry, void *context) {
  struct repeater *repeater = context;
  const int *number = data_entry_int(entry);
  size_t length = strlen(repeater->calls);
  char *rest = repeater->calls + length;
  if (number == NULL) {
    (void)snprintf(rest, CALLS_SIZE - length, "_ ");  // The room is enough for each test, here and below.
    return data_entries_create(1);
  }
  (void)snprintf(rest, CALLS_SIZE - length, "%d ", *number);
  struct data_entries *numbers = data_entries_create(*number);
  for (int i = 0; i < *number; i++) {
    struct data_entry *copy = data_entry_create_int(*number + (i + 1) * repeater->step);
    if (data_entries_set(numbers, i, copy) != 0) {
      data_entries_destroy(numbers);
      return NULL;
    }
  }
  return numbers;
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
  int failure_count = notation_check("the entries of each call, one after the other", encoded, "13 23 33>11;_ 12 22>;>14 24 34 44");
  failure_count += unit_test_text("the inputs come first, row by row", repeater.calls, "3 0 1 _ 2 4 ");
  failure_count += notation_check("the raw dataset stays", raw, "3 0>1;_ 2>;>4");
  dataset_destroy(encoded);
  dataset_destroy(raw);
  return failure_count;
}

/**
 * Refuse every entry.
 *
 * @param const struct data_entry *entry
 *   Not used.
 * @param void *context
 *   The reason, a const int *, which goes to errno. 0 leaves errno as it is.
 *
 * @return struct data_entries*
 *   NULL.
 */
static struct data_entries *refuse(const struct data_entry *entry, void *context) {
  (void)entry;
  const int *reason = context;
  if (*reason != 0) {
    errno = *reason;
  }
  return NULL;
}

/**
 * Encode with an encoder that has to fail, and check the reason.
 *
 * @param const char *name
 *   Which check it is.
 * @param struct data_entries *(*encode_entry)(const struct data_entry *entry, void *context)
 *   The encoder, or NULL.
 * @param void *context
 *   What it gets.
 * @param int expected_reason
 *   The reason that is expected.
 *
 * @return int
 *   The number of checks that failed: 0 or 1.
 */
static int check_failure(const char *name, struct data_entries *(*encode_entry)(const struct data_entry *entry, void *context), void *context, int expected_reason) {
  struct dataset *raw = notation_make("1>2;3>4");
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
 * Give an entry whose end changes errno, until the calls are used up.
 *
 * @param const struct data_entry *entry
 *   Not used.
 * @param void *context
 *   How many calls are left before it refuses, an int *.
 *
 * @return struct data_entries*
 *   A new collection; NULL with EDOM in errno when no call is left.
 */
static struct data_entries *encode_until_refusal(const struct data_entry *entry, void *context) {
  (void)entry;
  int *calls_left = context;
  if (*calls_left == 0) {
    errno = EDOM;
    return NULL;
  }
  (*calls_left)--;
  struct data_entries *encoded = data_entries_create(1);
  struct data_entry *noisy_entry = data_entry_create(context, destroy_with_error);
  if (data_entries_set(encoded, 0, noisy_entry) != 0) {
    data_entries_destroy(encoded);
    return NULL;
  }
  return encoded;
}

/**
 * Check that the reason outlives everything that is destroyed after it: the inputs of the same
 * row, and the row before it.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_kept_reason(void) {
  int calls_left = 1;
  int failure_count = check_failure("the reason stays when the inputs of the row are destroyed", encode_until_refusal, &calls_left, EDOM);
  calls_left = 2;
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
 * Give the same collection for each entry, which isn't allowed.
 *
 * @param const struct data_entry *entry
 *   Not used.
 * @param void *context
 *   The collection.
 *
 * @return struct data_entries*
 *   The collection.
 */
static struct data_entries *give_again(const struct data_entry *entry, void *context) {
  (void)entry;
  return context;
}

/**
 * Check collections that aren't new.
 *
 * @return int
 *   The number of checks that failed.
 */
static int check_old_collections(void) {
  struct dataset *other = notation_make("5>6");
  const struct data_row *row = dataset_first_row(other);
  struct data_entries *outputs = data_row_outputs(row);
  int failure_count = check_failure("the encoder gives the collection of a row", give_again, outputs, EINVAL);
  failure_count += notation_check("the row keeps its collection", other, "5>6");
  dataset_destroy(other);

  // Two inputs, so the second call gives what the library has taken over with the first one.
  struct dataset *raw = notation_make("1 2>");
  struct data_entries *same = data_entries_create(1);
  errno = 0;
  struct dataset *encoded = dataset_encode(raw, give_again, same);
  int reason = errno;
  dataset_destroy(encoded);
  dataset_destroy(raw);
  return failure_count + unit_test_report("dataset_encode()", encoded == NULL && reason == EINVAL, "the encoder gives one collection twice");
}

/** {@inheritdoc} */
int run_encode_unit_tests(void) {
  int failure_count = check_calls();
  failure_count += check_reasons();
  failure_count += check_kept_reason();
  failure_count += check_old_collections();
  return (failure_count == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}
