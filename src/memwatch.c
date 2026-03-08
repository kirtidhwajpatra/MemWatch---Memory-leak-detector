#define _GNU_SOURCE 1
#include "tracker.h"
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>

__thread int tracking_disabled = 0;
static int initialized = 0;
static int destroyed = 0;

#ifdef __APPLE__

// macOS Implementation using DYLD_INTERPOSE
#define DYLD_INTERPOSE(_replacement, _replacee)                                \
  __attribute__((used)) static struct {                                        \
    const void *replacement;                                                   \
    const void *replacee;                                                      \
  } _interpose_##_replacee __attribute__((section("__DATA,__interpose"))) = {  \
      (const void *)(unsigned long)&_replacement,                              \
      (const void *)(unsigned long)&_replacee};

void *memwatch_malloc(size_t size);
void *memwatch_calloc(size_t nmemb, size_t size);
void *memwatch_realloc(void *ptr, size_t size);
void memwatch_free(void *ptr);

DYLD_INTERPOSE(memwatch_malloc, malloc)
DYLD_INTERPOSE(memwatch_calloc, calloc)
DYLD_INTERPOSE(memwatch_realloc, realloc)
DYLD_INTERPOSE(memwatch_free, free)

static void memwatch_init(void) {
  if (initialized)
    return;
  initialized = 1;
  tracking_disabled = 1;
  tracker_init();
  tracking_disabled = 0;
}

static void __attribute__((constructor)) memwatch_constructor(void) {
  memwatch_init();
}
static void __attribute__((destructor)) memwatch_destructor(void) {
  if (destroyed)
    return;
  destroyed = 1;
  tracking_disabled = 1;
  report_leaks();
  tracker_destroy();
}

void *memwatch_malloc(size_t size) {
  if (!initialized)
    memwatch_init();
  if (tracking_disabled)
    return malloc(size);

  tracking_disabled = 1;
  void *ptr = malloc(size);
  if (ptr)
    track_allocation(ptr, size);
  tracking_disabled = 0;
  return ptr;
}

void *memwatch_calloc(size_t nmemb, size_t size) {
  if (!initialized)
    memwatch_init();
  if (tracking_disabled)
    return calloc(nmemb, size);

  tracking_disabled = 1;
  void *ptr = calloc(nmemb, size);
  if (ptr)
    track_allocation(ptr, nmemb * size);
  tracking_disabled = 0;
  return ptr;
}

void *memwatch_realloc(void *ptr, size_t size) {
  if (!initialized)
    memwatch_init();
  if (!ptr)
    return memwatch_malloc(size);
  if (size == 0) {
    memwatch_free(ptr);
    return NULL;
  }

  if (tracking_disabled)
    return realloc(ptr, size);

  tracking_disabled = 1;
  void *new_ptr = realloc(ptr, size);
  if (new_ptr && new_ptr != ptr) {
    track_deallocation(ptr);
    track_allocation(new_ptr, size);
  } else if (new_ptr && new_ptr == ptr) {
    track_deallocation(ptr);
    track_allocation(new_ptr, size);
  }
  tracking_disabled = 0;
  return new_ptr;
}

void memwatch_free(void *ptr) {
  if (!ptr)
    return;
  if (!initialized)
    memwatch_init();
  if (tracking_disabled) {
    free(ptr);
    return;
  }

  tracking_disabled = 1;
  int is_valid = track_deallocation(ptr);
  if (is_valid) {
    free(ptr);
  }
  tracking_disabled = 0;
}

#else

// Linux Implementation using LD_PRELOAD and dlsym
static void *(*real_malloc)(size_t) = NULL;
static void *(*real_calloc)(size_t, size_t) = NULL;
static void *(*real_realloc)(void *, size_t) = NULL;
static void (*real_free)(void *) = NULL;

#define DUMMY_BUFFER_SIZE 8192
static char dummy_buffer[DUMMY_BUFFER_SIZE];
static size_t dummy_offset = 0;

static void memwatch_init(void) {
  if (initialized)
    return;
  initialized = 1;
  tracking_disabled = 1;

  real_malloc = dlsym(RTLD_NEXT, "malloc");
  real_calloc = dlsym(RTLD_NEXT, "calloc");
  real_realloc = dlsym(RTLD_NEXT, "realloc");
  real_free = dlsym(RTLD_NEXT, "free");

  if (!real_malloc || !real_calloc || !real_realloc || !real_free) {
    fprintf(stderr, "MemWatch: Failed to resolve standard memory functions.\n");
  } else {
    tracker_init();
  }
  tracking_disabled = 0;
}

static void __attribute__((constructor)) memwatch_constructor(void) {
  memwatch_init();
}
static void __attribute__((destructor)) memwatch_destructor(void) {
  if (destroyed)
    return;
  destroyed = 1;
  tracking_disabled = 1;
  report_leaks();
  tracker_destroy();
}

void *malloc(size_t size) {
  if (!initialized)
    memwatch_init();
  if (tracking_disabled || !real_malloc) {
    if (real_malloc)
      return real_malloc(size);
    return NULL;
  }
  tracking_disabled = 1;
  void *ptr = real_malloc(size);
  if (ptr)
    track_allocation(ptr, size);
  tracking_disabled = 0;
  return ptr;
}

void *calloc(size_t nmemb, size_t size) {
  if (!real_calloc) {
    if (dummy_offset + nmemb * size <= DUMMY_BUFFER_SIZE) {
      void *ptr = dummy_buffer + dummy_offset;
      dummy_offset += nmemb * size;
      return ptr;
    }
    return NULL;
  }
  if (!initialized)
    memwatch_init();
  if (tracking_disabled)
    return real_calloc(nmemb, size);

  tracking_disabled = 1;
  void *ptr = real_calloc(nmemb, size);
  if (ptr)
    track_allocation(ptr, nmemb * size);
  tracking_disabled = 0;
  return ptr;
}

void *realloc(void *ptr, size_t size) {
  if (!initialized)
    memwatch_init();
  if (!ptr)
    return malloc(size);
  if (size == 0) {
    free(ptr);
    return NULL;
  }

  if (tracking_disabled || !real_realloc) {
    if (real_realloc)
      return real_realloc(ptr, size);
    return NULL;
  }

  tracking_disabled = 1;
  void *new_ptr = real_realloc(ptr, size);
  if (new_ptr && new_ptr != ptr) {
    track_deallocation(ptr);
    track_allocation(new_ptr, size);
  } else if (new_ptr && new_ptr == ptr) {
    track_deallocation(ptr);
    track_allocation(new_ptr, size);
  }
  tracking_disabled = 0;
  return new_ptr;
}

void free(void *ptr) {
  if (!ptr)
    return;
  if (!real_free) {
    if ((char *)ptr >= dummy_buffer &&
        (char *)ptr < dummy_buffer + DUMMY_BUFFER_SIZE)
      return;
    return;
  }
  if (!initialized)
    memwatch_init();
  if (tracking_disabled) {
    real_free(ptr);
    return;
  }

  tracking_disabled = 1;
  int is_valid = track_deallocation(ptr);
  if (is_valid) {
    real_free(ptr);
  }
  tracking_disabled = 0;
}
#endif
