#include <stdio.h>
#include <string.h>
#include <time.h>
#include "lru_cache.h"
#include "rxi_log.h"
#include "uthash.h"
#include "utlist.h"

static time_t time_now() { return time(NULL); }

static void evict_entry(LRUCache *cache, LRUEntry *e) {
  log_debug("evicting image cache entry \"%s\"", e->key);
  DL_DELETE(cache->head, e);

  HASH_DEL(cache->table, e);

  free(e->key);
  if (cache->free_value)
    cache->free_value(e->value);
  free(e);
  cache->size--;
}

static int is_expired(LRUEntry *e, time_t max_ttl) {
  //
  // We do not want to evict info pointing to an image that is
  // currently "in use", i.e. client(s) are reading the data and
  // haven't finished yet
  //
  imgdata_t *imgdata = e->value;
  if (imgdata->active > 0) {
    return 0;
  }
  return time_now() - e->last_access > max_ttl;
}

static void purge_expired_entries(LRUCache *cache) {
  LRUEntry *curr, *tmp;
  time_t now = time_now();

  // DL_FOREACH_SAFE starts at cache->head (the LRU/Oldest entry)
  DL_FOREACH_SAFE(cache->head, curr, tmp) {
    if (!is_expired(curr, cache->max_ttl)) {
      // Found a fresh entry. Since we start at the oldest end,
      // all subsequent entries (closer to the tail/MRU) must also be fresh.
      break;
    }
    evict_entry(cache, curr);
  }
}


LRUCache *lru_create(size_t capacity, time_t max_ttl,
                     void (*free_value)(imgdata_t *)) {
  LRUCache *c = malloc(sizeof(LRUCache));
  c->table = NULL;
  c->head = NULL;
  c->capacity = capacity;
  c->max_ttl = max_ttl;
  c->size = 0;
  c->free_value = free_value;
  return c;
}

void lru_free(LRUCache *cache) {
  LRUEntry *e, *tmp;
  HASH_ITER(hh, cache->table, e, tmp) { evict_entry(cache, e); }
  free(cache);
}

imgdata_t *lru_get(LRUCache *cache, const char *key) {

  purge_expired_entries(cache);

  LRUEntry *e;
  HASH_FIND_STR(cache->table, key, e);

  if (!e) {
    return NULL;
  }
  // 1. **LRU Update:** Move to the TAIL of the list (Most Recently Used)
  DL_DELETE(cache->head, e);
  DL_APPEND(cache->head, e); // Move to the end

  // 2. **TTL Update:** Reset the last access time
  e->last_access = time_now();
  return e->value;
}

void lru_set(LRUCache *cache, const char *key, imgdata_t *value) {

  purge_expired_entries(cache);
  LRUEntry *e;
  HASH_FIND_STR(cache->table, key, e);

  if (e) {
    if (cache->free_value)
      cache->free_value(e->value);
    // 1. **LRU Update:** Move to the TAIL of the list (MRU)
    DL_DELETE(cache->head, e);
    DL_APPEND(cache->head, e);
    e->value = value;
    e->last_access = time_now();
    return;
  }
  // New entry, see if it fits 
  if (cache->size == cache->capacity) {
    log_debug("lru_set: cache capacity reached, remove oldest entry");
    evict_entry(cache, cache->head);
  }
  e = malloc(sizeof(LRUEntry));
  e->key = strdup(key);
  e->value = value;
  e->last_access = time_now();

  DL_APPEND(cache->head, e);

  HASH_ADD_KEYPTR(hh, cache->table, e->key, strlen(e->key), e);

  cache->size++;
  log_debug("lru_set: cache size: %d/%d", cache->size, cache->capacity);
}
