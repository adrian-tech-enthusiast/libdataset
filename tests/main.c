#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <allocator.h>
#include <allocator_counter.h>
#include <test.h>
#include "allocation_unit_tests.h"
#include "arithmetic_operations.h"
#include "dataset_unit_tests.h"

/**
 * Encodes a dataset of additions in three steps, and prints each step.
 *
 * @return int
 *   EXIT_SUCCESS when every step was made and printed, otherwise EXIT_FAILURE.
 */
static int print_additions(void) {
  // A character's place in this list is its number.
  const char tokens[] = "0123456789+ ";
  const int tokens_size = (int)strlen(tokens);
  // A step without the one before it gives NULL, and NULL can't be printed.
  struct dataset *additions = create_additions();
  struct dataset *texts = dataset_string_encode(additions);
  struct dataset *numbers = dataset_int_encode(texts, tokens, tokens_size);
  struct dataset *vectors = dataset_one_hot_encode(numbers, tokens_size);
  int status = dataset_print(additions, data_entry_print_int);
  status += dataset_print(texts, data_entry_print_string);
  status += dataset_print(numbers, data_entry_print_int);
  status += dataset_print(vectors, data_entry_print_vector);
  dataset_destroy(additions);
  dataset_destroy(texts);
  dataset_destroy(numbers);
  dataset_destroy(vectors);
  return (status == 0) ? EXIT_SUCCESS : EXIT_FAILURE;
}

/**
 * Room for the name of a check: its text, and two numbers of up to 20 digits.
 */
#define MAIN_NAME_SIZE 80

/**
 * Runs all tests, and checks after each group that no block is left.
 *
 * @return int
 *   EXIT_SUCCESS when every test passed, otherwise EXIT_FAILURE.
 */
int main(void) {
  // The counter stands before malloc(), and has to stay as long as the program
  // uses memory.
  static struct allocator_counter counter;
  if (allocator_counter_start(&counter, NULL) != 0) {
    return unit_test_report("allocator_counter_start()", 0, "the counter could not be started");
  }
  const struct allocator counting_allocator = allocator_counter_functions(&counter);
  if (allocator_set(&counting_allocator) != 0) {
    return unit_test_report("allocator_set()", 0, "the counter could not be set as the allocator");
  }

  int (*groups[])(void) = {
    run_dataset_unit_tests,
    print_additions
  };
  for (size_t i = 0; i < sizeof(groups) / sizeof(groups[0]); i++) {
    const int status = groups[i]();
    const size_t block_count = allocator_counter_blocks(&counter);
    char name[MAIN_NAME_SIZE];
    snprintf(name, sizeof(name), "%zu blocks are left after test group %zu", block_count, i + 1);
    const int left = unit_test_report("allocator_counter_blocks()", block_count == 0, name);
    if ((status != EXIT_SUCCESS) || (left != 0)) {
      return EXIT_FAILURE;
    }
  }
  return run_allocation_unit_tests(&counter);
}
