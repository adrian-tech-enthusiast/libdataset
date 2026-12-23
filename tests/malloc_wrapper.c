#include <stddef.h>
#include "malloc_wrapper.h"

/**
 * The wrapper serves the build that links the test app with -Wl,--wrap=malloc
 * and defines LIBDATASET_TEST_MALLOC_WRAPPER (the canonical test build,
 * .github/build.sh); every other build compiles it away.
 */
#ifdef LIBDATASET_TEST_MALLOC_WRAPPER

/**
 * The C library's malloc(): the linker gives it this name when it redirects
 * every call of the app to __wrap_malloc().
 *
 * @param size_t size
 *   The number of bytes to allocate.
 *
 * @return void*
 *   The new block; otherwise NULL.
 */
void *__real_malloc(size_t size);

/**
 * Serve one malloc call of the test app.
 *
 * The linker redirects every malloc call in the app here
 * (-Wl,--wrap=malloc). It counts the call and either fails it, when the test
 * asked for this call number to fail, or serves it from the real allocator. A
 * call for 0 bytes gets NULL, as the C standard allows: an empty collection must
 * work on such a system too.
 *
 * @param size_t size
 *   The number of bytes to allocate.
 *
 * @return void*
 *   The allocated block, or NULL for 0 bytes and for the call number the test
 *   asked to fail.
 */
void *__wrap_malloc(size_t size);

/**
 * The number of calls since the last reset, and the number of the call to fail
 * (0 fails none). The tests are single-threaded, so plain globals need no lock.
 */
static int call_count = 0;
static int fail_call_number = 0;

/** {@inheritdoc} */
void malloc_wrapper_reset(void) {
  // Forget every call seen so far, and fail no call.
  call_count = 0;
  fail_call_number = 0;
}

/** {@inheritdoc} */
void malloc_wrapper_fail_call_number(int call_number) {
  // Fail this call number from now on, and only until the next reset.
  fail_call_number = call_number;
}

/** {@inheritdoc} */
int malloc_wrapper_call_count(void) {
  // Return the number of calls seen since the last reset.
  return call_count;
}

/** {@inheritdoc} */
void *__wrap_malloc(size_t size) {
  // Count the call.
  call_count = call_count + 1;
  // Fail the call the test asked for, and only that one.
  if (fail_call_number != 0 && call_count == fail_call_number) {
    return NULL;
  }
  // Give no block for 0 bytes.
  if (size == 0) {
    return NULL;
  }
  // Serve the call from the real allocator.
  void *block = __real_malloc(size);
  // Return the allocated block.
  return block;
}

#endif // LIBDATASET_TEST_MALLOC_WRAPPER
