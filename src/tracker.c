#include "tracker.h"
#include <execinfo.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <time.h>

hashmap_t *alloc_map = NULL;
static pthread_mutex_t tracker_mutex = PTHREAD_MUTEX_INITIALIZER;

size_t total_allocations = 0;
size_t total_frees = 0;
size_t double_invalid_frees = 0;

void tracker_init(void) {
  pthread_mutex_lock(&tracker_mutex);
  if (!alloc_map) {
    alloc_map = hashmap_create(10007); // Prime number of buckets
  }
  pthread_mutex_unlock(&tracker_mutex);
}

void tracker_destroy(void) {
  pthread_mutex_lock(&tracker_mutex);
  if (alloc_map) {
    hashmap_destroy(alloc_map);
    alloc_map = NULL;
  }
  pthread_mutex_unlock(&tracker_mutex);
}

void track_allocation(void *ptr, size_t size) {
  if (!ptr || !alloc_map)
    return;

  alloc_info_t *info = (alloc_info_t *)malloc(sizeof(alloc_info_t));
  if (!info)
    return; // Silent tracking failure if our internal tracking alloc fails

  info->ptr = ptr;
  info->size = size;
  info->timestamp = time(NULL);
  info->thread_id = pthread_self();

  // Capture stack trace (we skip some top frames later in reporting if needed)
  info->num_frames = backtrace(info->stack_frames, MAX_STACK_FRAMES);

  pthread_mutex_lock(&tracker_mutex);
  hashmap_insert(alloc_map, info);
  total_allocations++;
  pthread_mutex_unlock(&tracker_mutex);
}

int track_deallocation(void *ptr) {
  if (!ptr || !alloc_map)
    return 0;

  int valid = 0;
  pthread_mutex_lock(&tracker_mutex);
  alloc_info_t *info = hashmap_remove(alloc_map, ptr);
  if (info) {
    total_frees++;
    free(info);
    valid = 1;
  } else {
    // Did not find this pointer. It could be a double free or invalid free.
    double_invalid_frees++;
  }
  pthread_mutex_unlock(&tracker_mutex);
  return valid;
}
