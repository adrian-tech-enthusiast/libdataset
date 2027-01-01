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
 * @file entry_unit_tests.h
 * @brief The tests of one entry: its value is a copy, and only the call for its type gives it.
 */

#ifndef ENTRY_UNIT_TESTS_H
#define ENTRY_UNIT_TESTS_H

#include <stddef.h>

/**
 * Run the tests of one entry: its value is a copy, and only the call for its type gives it.
 *
 * @return size_t
 *   The number of failures.
 */
size_t run_entry_unit_tests(void);

#endif // ENTRY_UNIT_TESTS_H
