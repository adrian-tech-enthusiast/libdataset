#ifndef ARITHMETIC_OPERATIONS_H
#define ARITHMETIC_OPERATIONS_H

#include "../include/dataset.h"

/**
 * Creates a dataset of ten additions.
 *
 * Each row has two whole numbers as its inputs, and their sum as its output. The
 * numbers are the same in every run.
 *
 * @return struct dataset*
 *   The dataset, or NULL when the memory is missing.
 */
struct dataset *create_additions(void);

#endif // ARITHMETIC_OPERATIONS_H
