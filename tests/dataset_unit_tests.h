#ifndef DATASET_UNIT_TESTS_H
#define DATASET_UNIT_TESTS_H

/**
 * Runs all the unit tests for the library's public functions.
 *
 * The tests cover every public function declared in the library's header:
 * the data entry, data entries, data row and dataset create, destroy and
 * append functions; the print functions; and the encoding functions. Each
 * test prints one line per case, "[Passed]" or "[Failed]", and the suite
 * fails when any case fails.
 *
 * @return int
 *   Returns EXIT_SUCCESS if all tests pass, otherwise returns EXIT_FAILURE.
 */
int run_dataset_unit_tests(void);

#endif // DATASET_UNIT_TESTS_H
