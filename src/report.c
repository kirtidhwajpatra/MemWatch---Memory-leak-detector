#include "tracker.h"
#include <execinfo.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

extern hashmap_t *alloc_map;
extern size_t total_allocations;
extern size_t total_frees;
extern size_t double_invalid_frees;

void report_leaks(void) {
  if (!alloc_map)
    return;

  size_t leaked_allocs = 0;
  size_t total_leaked_memory = 0;

  fprintf(stderr, "\n===== MEMWATCH REPORT =====\n\n");
  fprintf(stderr, "Total allocations: %zu\n", total_allocations);
  fprintf(stderr, "Total frees: %zu\n", total_frees);
  if (double_invalid_frees > 0) {
    fprintf(stderr, "Invalid/Double frees detected: %zu\n",
            double_invalid_frees);
  }

  fprintf(stderr, "\nLeaked allocations:\n\n");

  int leak_counter = 1;
  for (size_t i = 0; i < alloc_map->num_buckets; i++) {
    alloc_info_t *curr = alloc_map->buckets[i];
    while (curr) {
      // Resolve symbols dynamically
      char **symbols = backtrace_symbols(curr->stack_frames, curr->num_frames);
      if (symbols) {
        int is_system_leak = 0;

        // Scan to see if this leak originated strictly from Apple system setup.
        for (int j = 0; j < curr->num_frames; j++) {
          if (strstr(symbols[j], "libsystem_initializer") ||
              strstr(symbols[j], "libdyld") ||
              strstr(symbols[j], "dyld`start") ||
              strstr(symbols[j], "libxpc_initializer")) {
            is_system_leak = 1;
            break;
          }
        }

        if (!is_system_leak) {
          leaked_allocs++;
          total_leaked_memory += curr->size;

          fprintf(stderr, "Leak %zu:\n", leaked_allocs);
          fprintf(stderr, "Address: %p\n", curr->ptr);
          fprintf(stderr, "Size: %zu bytes\n", curr->size);
          fprintf(stderr, "Allocated at:\n");

          // Ignore top frames related to memwatch tracking internals
          for (int j = 0; j < curr->num_frames; j++) {
            if (strstr(symbols[j], "track_allocation") ||
                strstr(symbols[j], "memwatch")) {
              continue;
            }
            if (strstr(symbols[j], " malloc") ||
                strstr(symbols[j], " calloc") ||
                strstr(symbols[j], " realloc")) {
              continue;
            }
            fprintf(stderr, "  %s\n", symbols[j]);
          }
          fprintf(stderr, "\n");
        }
        free(symbols);
      } else {
        leaked_allocs++;
        total_leaked_memory += curr->size;
        fprintf(stderr, "Leak %zu:\n", leaked_allocs);
        fprintf(stderr, "Address: %p\n", curr->ptr);
        fprintf(stderr, "Size: %zu bytes\n", curr->size);
        fprintf(stderr, "Allocated at:\n");
        for (int j = 0; j < curr->num_frames; j++) {
          fprintf(stderr, "  [%p]\n", curr->stack_frames[j]);
        }
        fprintf(stderr, "\n");
      }
      fprintf(stderr, "\n");

      curr = curr->next;
    }
  }

  if (leaked_allocs == 0) {
    fprintf(stderr, "No leaks detected!\n");
  }

  fprintf(stderr, "Total leaked memory: %zu bytes\n", total_leaked_memory);
  fprintf(stderr, "===========================\n\n");
}
