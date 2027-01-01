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
 * @file text_unit_tests.c
 * @brief The tests of the texts that an entry, a collection and a dataset are written as.
 */

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <test.h>
#include <test_files.h>
#include <test_surroundings.h>
#include "../include/dataset.h"
#include "notation.h"
#include "text_unit_tests.h"

/**
 * The room for the texts here on a disk that fills up, which is longer than each of them.
 */
#define DISK_BUFFER_SIZE 4096

/**
 * The length of a text that is written in more than one step.
 */
#define LONG_TEXT_LENGTH 10000

/**
 * How many bytes of a text the library writes at once.
 */
#define PIECE_SIZE 1024

/**
 * The length of a text that needs three pieces, for disks that fill up.
 */
#define THREE_PIECES_LENGTH 2500

/**
 * The line before and behind the rows of a dataset.
 */
#define FRAME_LINE "-----------------------------------------------\n"

/**
 * The function that a case is for.
 */
enum writer {

  /**
   * data_entry_write_text(), with the first input of the first row.
   */
  ENTRY_WRITER,

  /**
   * data_entries_write_text(), with the inputs of the first row.
   */
  ENTRIES_WRITER,

  /**
   * dataset_write_text().
   */
  DATASET_WRITER,
};

/**
 * What is written, and its text.
 */
struct text_case {

  /**
   * What is written, for the line of the check.
   *
   * @var const char *name.
   */
  const char *name;

  /**
   * The function.
   *
   * @var enum writer writer.
   */
  enum writer writer;

  /**
   * The dataset, as notation_make() takes it.
   *
   * @var const char *notation.
   */
  const char *notation;

  /**
   * The text.
   *
   * @var const char *expected.
   */
  const char *expected;
};

/**
 * What the functions write in English.
 */
static const struct text_case text_cases[] = {
  {"an integer", ENTRY_WRITER, "42>", "42"},
  {"the smallest integer", ENTRY_WRITER, "-2147483648>", "-2147483648"},
  {"a text", ENTRY_WRITER, "'12+34'>", "'12+34'"},
  {"an empty text between its quotes", ENTRY_WRITER, "''>", "''"},
  {"a text with a line break", ENTRY_WRITER, "'12\n34'>", "'12 34'"},
  {"a text with an escape sequence", ENTRY_WRITER, "'12\x1B" "c34'>", "'12 c34'"},
  {"a text with a control character of two bytes", ENTRY_WRITER, "'12\xC2\x85" "34\xC3\xA9'>", "'12 34\xC3\xA9'"},
  {"a text of control characters alone", ENTRY_WRITER, "'\t\r\x7F'>", "'   '"},
  {"a vector", ENTRY_WRITER, "[105]>", "[1.0000000000000, 0.0000000000000, 5.0000000000000]"},
  {"a vector of one value", ENTRY_WRITER, "[0]>", "[0.0000000000000]"},
  {"a byte of the test's own", ENTRY_WRITER, "#>", "<1 bytes>"},
  {"entries of each type with commas", ENTRIES_WRITER, "7 'seven' [07] #>8", "7, 'seven', [0.0000000000000, 7.0000000000000], <1 bytes>"},
  {"one entry", ENTRIES_WRITER, "3>8", "3"},
  {"no entries", ENTRIES_WRITER, ">8", ""},
  {"three rows, the last one without inputs and outputs", DATASET_WRITER, "1 2>3;4 5>9;>", FRAME_LINE "Dataset: # rows 3.\nRow #1: Input [1, 2] - Output [3]\nRow #2: Input [4, 5] - Output [9]\nRow #3: Input [] - Output []\n" FRAME_LINE},
  {"a row of texts and a vector", DATASET_WRITER, "'12' '30'>[10]", FRAME_LINE "Dataset: # rows 1.\nRow #1: Input ['12', '30'] - Output [[1.0000000000000, 0.0000000000000]]\n" FRAME_LINE},
  {"a row stays on its line", DATASET_WRITER, "'1\n2' 3>'4\r'", FRAME_LINE "Dataset: # rows 1.\nRow #1: Input ['1 2', 3] - Output ['4 ']\n" FRAME_LINE},
  {"no rows", DATASET_WRITER, "", FRAME_LINE "Dataset: # rows 0.\n" FRAME_LINE},
};

/**
 * Write what a case is for.
 *
 * @param const struct text_case *test
 *   The case.
 * @param const struct dataset *data
 *   Its dataset.
 * @param FILE *stream
 *   The stream.
 *
 * @return enum dataset_status
 *   What the function gives.
 */
static enum dataset_status write_case(const struct text_case *test, const struct dataset *data, FILE *stream) {
  if (test->writer == DATASET_WRITER) {
    return dataset_write_text(data, stream);
  }
  const struct data_row *row = dataset_row_at(data, 0);
  const struct data_entries *inputs = data_row_view_inputs(row);
  if (test->writer == ENTRIES_WRITER) {
    return data_entries_write_text(inputs, stream);
  }
  const struct data_entry *entry = data_entries_at(inputs, 0);
  return data_entry_write_text(entry, stream);
}

/**
 * Check the text of a case.
 *
 * @param const struct text_case *test
 *   The case.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_text(const struct text_case *test) {
  FILE *stream = unit_test_open_text("");
  if (stream == NULL) {
    return unit_test_report(test->name, "gets an empty file", false);
  }
  struct dataset *data = notation_make(test->notation);
  enum dataset_status status = write_case(test, data, stream);
  size_t failure_count = unit_test_report(test->name, "is written", status == DATASET_OK);
  int seek_result = fseek(stream, 0, SEEK_SET);
  failure_count += unit_test_report(test->name, "can be read again", seek_result == 0);
  failure_count += unit_test_stream_text(test->name, stream, test->expected);
  fclose(stream);
  dataset_destroy(&data);
  return failure_count;
}

/**
 * Check the text of a case on disks that fill up, one for each place in the text.
 *
 * @param const struct text_case *test
 *   The case.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_full_disks(const struct text_case *test) {
  struct dataset *data = notation_make(test->notation);
  size_t length = strlen(test->expected);
  size_t right_count = 0;
  for (size_t room = 0; room <= length; room++) {
    char buffer[DISK_BUFFER_SIZE] = "";
    FILE *disk = unit_test_open_nearly_full_disk(buffer, sizeof(buffer), room);
    if (disk == NULL) {
      dataset_destroy(&data);
      return unit_test_report(test->name, "gets a disk that fills up", false);
    }
    enum dataset_status status = write_case(test, data, disk);
    enum dataset_status expected_status = (room < length) ? DATASET_WRITE_FAILED : DATASET_OK;
    right_count += (status == expected_status);
    (void)fclose(disk); // It fails, as every disk here does.
  }
  dataset_destroy(&data);
  return unit_test_report(test->name, "tells each disk that has no room for all of it", right_count == length + 1);
}

/**
 * Check a text that is written in more than one step, with a line break in it.
 *
 * @param size_t length
 *   The length of the text, at most LONG_TEXT_LENGTH.
 * @param size_t place
 *   The index of the line break.
 * @param const char *name
 *   What the text is, for the line of the check. The number behind it is the place.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_long_text(size_t length, size_t place, const char *name) {
  static char text[LONG_TEXT_LENGTH + 1];
  static char expected[LONG_TEXT_LENGTH + 3];
  memset(text, 'x', length);
  text[length] = '\0';
  text[place] = '\n';

  // The same letters between two quotes, with a space.
  memset(expected, 'x', length + 2);
  expected[0] = '\'';
  expected[place + 1] = ' ';
  expected[length + 1] = '\'';
  expected[length + 2] = '\0';
  struct data_row *row = data_row_create();
  struct data_entries *inputs = data_row_get_inputs(row);
  data_entries_add_text(inputs, text);
  const struct data_entry *entry = data_entries_at(inputs, 0);
  FILE *stream = unit_test_open_text("");
  enum dataset_status status = data_entry_write_text(entry, stream);
  unit_test_begin_numbered_case(name, place);
  size_t failure_count = unit_test_report("data_entry_write_text()", "takes it", status == DATASET_OK);
  failure_count += unit_test_stream_text("the text", stream, expected);
  unit_test_end_case();
  fclose(stream);
  data_row_destroy(&row);
  return failure_count;
}

/**
 * Check a text of three pieces on disks that fill up at each place of it.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_long_text_on_full_disks(void) {
  char text[THREE_PIECES_LENGTH + 1];
  memset(text, 'x', THREE_PIECES_LENGTH);
  text[THREE_PIECES_LENGTH] = '\0';
  struct data_row *row = data_row_create();
  struct data_entries *inputs = data_row_get_inputs(row);
  data_entries_add_text(inputs, text);
  const struct data_entry *entry = data_entries_at(inputs, 0);

  // The two quotes are two bytes more.
  size_t written_length = THREE_PIECES_LENGTH + 2;
  size_t right_count = 0;
  for (size_t room = 0; room <= written_length; room++) {
    char buffer[DISK_BUFFER_SIZE] = "";
    FILE *disk = unit_test_open_nearly_full_disk(buffer, sizeof(buffer), room);
    if (disk == NULL) {
      data_row_destroy(&row);
      return unit_test_report("a text of three pieces", "gets a disk that fills up", false);
    }
    enum dataset_status status = data_entry_write_text(entry, disk);
    enum dataset_status expected_status = (room < written_length) ? DATASET_WRITE_FAILED : DATASET_OK;
    right_count += (status == expected_status);
    (void)fclose(disk); // It fails, as every disk here does.
  }
  data_row_destroy(&row);
  return unit_test_report("a text of three pieces", "tells each disk that has no room for all of it", right_count == written_length + 1);
}

/**
 * Check a vector in a language with a comma as its decimal sign.
 *
 * @param void *context
 *   Not used.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_spanish_text(void *context) {
  (void)context;
  static const struct text_case spanish = {"a vector in Spanish", ENTRY_WRITER, "[15]>", "[1,0000000000000, 5,0000000000000]"};
  return check_text(&spanish);
}

/**
 * Check what the functions refuse, and that they write nothing then.
 *
 * @return size_t
 *   The number of failures.
 */
static size_t check_refused_texts(void) {
  FILE *stream = unit_test_open_text("");
  if (stream == NULL) {
    return unit_test_report("the refused texts", "get an empty file", false);
  }
  struct dataset *data = notation_make("1>");
  const struct data_row *row = dataset_row_at(data, 0);
  const struct data_entries *inputs = data_row_view_inputs(row);
  const struct data_entries *outputs = data_row_view_outputs(row);
  const struct data_entry *entry = data_entries_at(inputs, 0);
  size_t right_count = (data_entry_write_text(NULL, stream) == DATASET_BAD_ARGUMENT);
  right_count += (data_entry_write_text(entry, NULL) == DATASET_BAD_ARGUMENT);
  right_count += (data_entries_write_text(NULL, stream) == DATASET_BAD_ARGUMENT);
  right_count += (data_entries_write_text(inputs, NULL) == DATASET_BAD_ARGUMENT);
  right_count += (data_entries_write_text(outputs, NULL) == DATASET_BAD_ARGUMENT);
  right_count += (dataset_write_text(NULL, stream) == DATASET_BAD_ARGUMENT);
  right_count += (dataset_write_text(data, NULL) == DATASET_BAD_ARGUMENT);
  size_t failure_count = unit_test_size("calls without an object or a stream that are refused", right_count, 7);
  int seek_result = fseek(stream, 0, SEEK_SET);
  failure_count += unit_test_report("the file after the refused texts", "can be read again", seek_result == 0);
  failure_count += unit_test_stream_text("the file after the refused texts", stream, "");
  fclose(stream);
  dataset_destroy(&data);
  return failure_count;
}

/** {@inheritdoc} */
size_t run_text_unit_tests(void) {
  size_t failure_count = 0;
  for (size_t i = 0; i < sizeof(text_cases) / sizeof(text_cases[0]); i++) {
    failure_count += check_text(&text_cases[i]);
    failure_count += check_full_disks(&text_cases[i]);
  }

  // The opening quote is the first byte of the first piece, so its last one is two places before.
  for (size_t place = PIECE_SIZE - 4; place <= PIECE_SIZE; place++) {
    failure_count += check_long_text(LONG_TEXT_LENGTH, place, "a long text with a line break at place");
  }

  // The closing quote is the last byte of a piece, or the only one of the next piece.
  for (size_t length = PIECE_SIZE - 3; length <= PIECE_SIZE; length++) {
    failure_count += check_long_text(length, length - 1, "a text that ends with a line break at place");
  }
  failure_count += check_long_text_on_full_disks();
  failure_count += unit_test_in_language("es_ES.utf8", "0,5", check_spanish_text, NULL);
  failure_count += check_refused_texts();
  return failure_count;
}
