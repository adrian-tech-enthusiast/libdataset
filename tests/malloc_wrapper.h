#ifndef MALLOC_WRAPPER_H
#define MALLOC_WRAPPER_H

/**
 * Reset the call counter.
 *
 * The wrapper (tests/malloc_wrapper.c) counts every malloc call of the test
 * app since the last reset, so a test can check that a function allocates
 * nothing before it refuses its input. It exists only in a build that defines
 * LIBDATASET_TEST_MALLOC_WRAPPER and links the test app with -Wl,--wrap=malloc;
 * every other build compiles the wrapper away.
 */
void malloc_wrapper_reset(void);

/**
 * The number of allocation calls seen since the last reset.
 *
 * @return int
 *   The number of calls the wrapper has seen.
 */
int malloc_wrapper_call_count(void);

#endif
