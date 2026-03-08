#include "hashmap.h"
#include <stdio.h>
#include <stdlib.h>

// Simple hash for pointers
static size_t hash_ptr(void *ptr, size_t num_buckets) {
  return ((uintptr_t)ptr >> 4) % num_buckets;
}

hashmap_t *hashmap_create(size_t num_buckets) {
  hashmap_t *map = (hashmap_t *)malloc(sizeof(hashmap_t));
  if (!map)
    return NULL;

  map->num_buckets = num_buckets;
  map->size = 0;
  map->buckets = (alloc_info_t **)calloc(num_buckets, sizeof(alloc_info_t *));

  if (!map->buckets) {
    free(map);
    return NULL;
  }

  return map;
}

void hashmap_destroy(hashmap_t *map) {
  if (!map)
    return;

  for (size_t i = 0; i < map->num_buckets; i++) {
    alloc_info_t *curr = map->buckets[i];
    while (curr) {
      alloc_info_t *next = curr->next;
      free(curr);
      curr = next;
    }
  }

  free(map->buckets);
  free(map);
}

int hashmap_insert(hashmap_t *map, alloc_info_t *info) {
  if (!map || !info)
    return -1;

  size_t idx = hash_ptr(info->ptr, map->num_buckets);
  info->next = map->buckets[idx];
  map->buckets[idx] = info;
  map->size++;

  return 0;
}

alloc_info_t *hashmap_remove(hashmap_t *map, void *ptr) {
  if (!map || !ptr)
    return NULL;

  size_t idx = hash_ptr(ptr, map->num_buckets);
  alloc_info_t *curr = map->buckets[idx];
  alloc_info_t *prev = NULL;

  while (curr) {
    if (curr->ptr == ptr) {
      if (prev) {
        prev->next = curr->next;
      } else {
        map->buckets[idx] = curr->next;
      }
      map->size--;
      return curr;
    }
    prev = curr;
    curr = curr->next;
  }

  return NULL; // Not found
}
