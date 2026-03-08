#ifndef TRACKER_H
#define TRACKER_H

#include "hashmap.h"
#include <stddef.h>

void tracker_init(void);
void tracker_destroy(void);

void track_allocation(void *ptr, size_t size);
int track_deallocation(void *ptr);

void report_leaks(void);

#endif // TRACKER_H
