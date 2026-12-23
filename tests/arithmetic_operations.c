#include <stdlib.h>
#include "arithmetic_operations.h"

/**
 * The number of numbers that each addition adds.
 */
#define ADDEND_COUNT 2

/**
 * Creates the row of one addition.
 *
 * @param const int *addends
 *   The ADDEND_COUNT numbers to add.
 *
 * @return struct data_row*
 *   The row with the numbers and their sum, or NULL when the memory is missing.
 */
static struct data_row *create_addition_row(const int *addends) {
  struct data_row *row = data_row_create();
  if (row == NULL) {
    return NULL;
  }
  row->inputs = data_entries_create(ADDEND_COUNT);
  row->outputs = data_entries_create(1);
  if (row->inputs == NULL || row->outputs == NULL) {
    data_row_destroy(row);
    return NULL;
  }
  // Fill the inputs. The row owns each entry from here on.
  int sum = 0;
  for (int i = 0; i < ADDEND_COUNT; i++) {
    row->inputs->entries[i] = data_entry_create_int(addends[i]);
    if (row->inputs->entries[i] == NULL) {
      data_row_destroy(row);
      return NULL;
    }
    sum += addends[i];
  }
  // Fill the output.
  row->outputs->entries[0] = data_entry_create_int(sum);
  if (row->outputs->entries[0] == NULL) {
    data_row_destroy(row);
    return NULL;
  }
  return row;
}

/** {@inheritdoc} */
struct dataset *create_additions(void) {
  const int additions[][ADDEND_COUNT] = {
    {12, 35}, {40, 10}, {27, 18}, {33, 33}, {10, 10},
    {19, 40}, {25, 14}, {38, 21}, {16, 29}, {31, 22}
  };
  const size_t addition_count = sizeof(additions) / sizeof(additions[0]);
  struct dataset *data = dataset_create();
  if (data == NULL) {
    return NULL;
  }
  for (size_t i = 0; i < addition_count; i++) {
    struct data_row *row = create_addition_row(additions[i]);
    const int status = dataset_append_row(data, row);
    if (status != 0) {
      data_row_destroy(row);
      dataset_destroy(data);
      return NULL;
    }
  }
  return data;
}
