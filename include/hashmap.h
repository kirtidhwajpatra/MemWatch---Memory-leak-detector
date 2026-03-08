#ifndef HASHMAP_H
#define HASHMAP_H

#include <stddef.h>
#include <stdint.h>
#include <pthread.h>
#include <time.h>

#define MAX_STACK_FRAMES 16

typedef struct alloc_info {
    void* ptr;
    size_t size;
    time_t timestamp;
    pthread_t thread_id;
    void* stack_frames[MAX_STACK_FRAMES];
    int num_frames;
    struct alloc_info* next;
} alloc_info_t;

typedef struct {
    alloc_info_t** buckets;
    size_t num_buckets;
    size_t size;
} hashmap_t;

hashmap_t* hashmap_create(size_t num_buckets);
void hashmap_destroy(hashmap_t* map);
int hashmap_insert(hashmap_t* map, alloc_info_t* info);
alloc_info_t* hashmap_remove(hashmap_t* map, void* ptr);

#endif // HASHMAP_H
