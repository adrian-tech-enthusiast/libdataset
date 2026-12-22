#include <stddef.h>
#include "malloc_wrapper.h"

// The wrapper serves the build that links the test app with -Wl,--wrap=malloc
// and defines LIBDATASET_TEST_MALLOC_WRAPPER (the canonical test build,
// .github/build.sh); every other build compiles it away.
#ifdef LIBDATASET_TEST_MALLOC_WRAPPER

// The real allocator: with -Wl,--wrap=malloc, every allocation call in the
// app is redirected to __wrap_malloc below, and __real_malloc resolves to the
// libc function itself.
void *__real_malloc(size_t size);

// The entry point the linker redirects the app's allocation calls to.
void *__wrap_malloc(size_t size);

// The number of calls since the last reset. The tests are single-threaded, so
// a plain global needs no lock.
static int call_count = 0;

/**
 * {@inheritdoc}
 */
void malloc_wrapper_reset(void) {
  // Forget every call seen so far.
  call_count = 0;
}

/**
 * {@inheritdoc}
 */
int malloc_wrapper_call_count(void) {
  // Return the number of calls seen since the last reset.
  return call_count;
}

/**
 * Serve one malloc call of the test app.
 *
 * The linker redirects every malloc call in the app here
 * (-Wl,--wrap=malloc). It counts the call and serves it from the real
 * allocator.
 *
 * @param size_t size
 *   The number of bytes to allocate.
 *
 * @return void*
 *   The allocated block.
 */
void *__wrap_malloc(size_t size) {
  // Count the call.
  call_count = call_count + 1;
  // Serve the call from the real allocator.
  void *block = __real_malloc(size);
  // Return the allocated block.
  return block;
}

#endif /* LIBDATASET_TEST_MALLOC_WRAPPER */
