#ifndef LRU_CACHE_H
#define LRU_CACHE_H

#include <stdlib.h>
#include <time.h>
#include "uthash.h"
#include "imgdata.h"

typedef struct LRUEntry {
    char *key;
    imgdata_t *value;
    time_t last_access;
    struct LRUEntry *prev;
    struct LRUEntry *next;
    UT_hash_handle hh;
} LRUEntry;

typedef struct {
    LRUEntry *table;
    LRUEntry *head;
    size_t capacity;
    size_t size;
    time_t max_ttl;
    void (*free_value)(imgdata_t *);
} LRUCache;

LRUCache *lru_create(size_t capacity, time_t ttl, void (*free_value)(imgdata_t *));
void lru_free(LRUCache *cache);
imgdata_t *lru_get(LRUCache *cache, const char *key);
void lru_set(LRUCache *cache, const char *key, imgdata_t *value);

#endif
