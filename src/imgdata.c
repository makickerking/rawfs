#include <assert.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "imgdata.h"
#include "path.h"
#include "rawdata.h"
#include "rxi_log.h"

#define HASHMAP_SIZE 4096
#define MAX_TTL 8 * 60 * 60 // 8 hrs

long hmsize = HASHMAP_SIZE;
long ttlsecs = MAX_TTL;

#ifdef USE_HASHMAP_C
#include "hashmap.h"

int imgdata_cmp(const void *a, const void *b, void *udata) {
  (void)udata;
  const imgdata_t *fi1 = (const imgdata_t *)a;
  const imgdata_t *fi2 = (const imgdata_t *)b;
  return (strcmp(fi1->path, fi2->path));
}

uint64_t imgdata_hash(const void *item, uint64_t seed0, uint64_t seed1) {
  const imgdata_t *imgdata = (const imgdata_t *)item;

  return hashmap_murmur(imgdata->path, strlen(imgdata->path), seed0, seed1);
}

void imgdata_delete(void *item) {
  imgdata_t *imgdata = (imgdata_t *)item;
  if (imgdata->img) {
    free(imgdata->img);
  }
  free(imgdata);
}

static struct hashmap *imgdatamap;

#else
#include "lru_cache.h"

static LRUCache *imgdatacache = NULL;
#endif

//
// Retrieve entry from map/cache
//
imgdata_t *get_entry(const char *path) {
#ifdef USE_HASHMAP_C
  return (imgdata_t *)hashmap_get(imgdatamap, &(imgdata_t){.path = path});
#else
  return (imgdata_t *)lru_get(imgdatacache, path);
#endif
}

// forward declaration
void imgdata_free(imgdata_t *imgdata);

//
// Add entry to mas/cache
//
void set_entry(imgdata_t *imgdata) {
#ifdef USE_HASHMAP_C
  hashmap_set(imgdatamap, imgdata);
#else
  lru_set(imgdatacache, imgdata->path, imgdata);
#endif
}

//
// Initialize map/cache to given size
//
void imgdata_init() {

#ifdef USE_HASHMAP_C
  if (imgdatamap) {
    return;
  }
#else
  if (imgdatacache) {
    return;
  }
#endif
  char *endptr;

  char *envvar = getenv("HASHMAP_SIZE");
  if (envvar) {
    hmsize = strtol(envvar, &endptr, 10);
    if (*endptr != '\0' || hmsize <= 0) {
      hmsize = HASHMAP_SIZE;
    }
  }
  envvar = getenv("TTL_SECS");
  if (envvar) {
    ttlsecs = strtol(envvar, &endptr, 10);
    if (*endptr != '\0' || ttlsecs <= 0) {
      ttlsecs = MAX_TTL;
    }
  }
#ifdef USE_HASHMAP_C
  log_debug("imgdata_init: map size: %d, ttl: %d secs", hmsize, ttlsecs);
  imgdatamap = hashmap_new(sizeof(imgdata_t), hmsize, 0, 0, imgdata_hash,
                           imgdata_cmp, imgdata_delete, NULL);
#else
  log_debug("imgdata_init: map size: %d, ttl: %d secs", hmsize, ttlsecs);
  imgdatacache = lru_create(hmsize, ttlsecs, imgdata_free);
#endif
}

void decr_active(imgdata_t *imgdata) {
  assert(imgdata->active > 0);
  imgdata->active -= 1;
}

void inc_active(imgdata_t *imgdata) {
  assert(imgdata->active >= 0);
  imgdata->active += 1;
}

imgdata_t *imgdata_open(const char *path, int flags) {
  imgdata_t *imgdata = imgdata_get(path);
  inc_active(imgdata);
  if (!imgdata->img) {
    size_t size;
    imgdata->img = raw_open(path, &size);
    imgdata->size = size;
  }
  return imgdata;
}

//
// Get image associated with map/cache entry
//
unsigned char *imgdata_get_image(imgdata_t *imgdata) {
  //
  // If this imgdata entry is pointing to an image,
  // but the image has not been loaded yet or has
  // been freed due to eviction, re-open it.
  if (path_is_image(imgdata->path) && !imgdata->img) {
    if (imgdata->active <= 0) {
      log_info(
          "imgdata_get_image: image contained in \"%s\" is gone, reload it",
          imgdata->path);
    }
    // As a side-effect, imgdata_openputs entry back into
    // map/cache. Thus, re-assign entry to parameter
    // and use new imgdata to retrieve the image data
    imgdata_open(imgdata->path, O_RDONLY);
    imgdata = imgdata_get(imgdata->path);
  }
  return imgdata->img;
}

//
// Get file size of image associated with map/cache entry
//
size_t imgdata_get_size(imgdata_t *imgdata) {

  // If this imgdata entry is pointing to an image,
  // but the image has not been loaded yet or has
  // been freed due to eviction, re-open it.
  if (path_is_image(imgdata->path) && !imgdata->size) {
    log_debug("imgdata_get_size: call imgdata_peek for %s", imgdata->path);
    // As a side-effect, imgdata_open puts entry back into
    // map/cache. Thus, re-assign entry to parameter
    // and use new imgdata to retrieve the image size
    imgdata_peek(imgdata->path);
    imgdata = imgdata_get(imgdata->path);
  }
  return imgdata->size;
}

const char *imgdata_get_path(imgdata_t *imgdata) {
  return (imgdata ? imgdata->path : "???");
}


imgdata_t *imgdata_create(const char *path) {

  log_trace("imgdata_create: \"%s\"", path);
  imgdata_t *imgdata = malloc(sizeof(imgdata_t));

  imgdata->img = NULL;
  imgdata->size = 0;
  imgdata->active = 0;
  imgdata->path = strdup(path);
  return imgdata;
}

imgdata_t *imgdata_peek(const char *path) {

  imgdata_t *imgdata = imgdata_get(path);
  if (imgdata->size == 0) {
    imgdata->size = raw_peek(path);
  }
  return imgdata;
}

size_t imgdata_write(const char *path, imgdata_t *imgdata) {
  FILE *ofp = fopen(path, "wb");
  if (!ofp) {
    log_error("imgdata_write: cannot open \"%s\"", path);
    return -errno;
  }
  unsigned char *img = imgdata_get_image(imgdata);
  if (img != NULL) {
    size_t written = fwrite(img, 1, imgdata->size, ofp);
    fclose(ofp);
    return written;
  } else {
    log_error("imgdata_write: no image data available for \"%s\"",
              imgdata->path);
    return -1;
  }
}

int imgdata_close(imgdata_t *imgdata) {
  if (!imgdata) {
    log_warn("imgdata_close called with non-existing data");
    return -1;
  }
  log_debug("imgdata_close: \"%s\" active: %d", imgdata->path, imgdata->active);
  if (imgdata->img) {
    decr_active(imgdata);
  }
  return 0;
}

void imgdata_free(imgdata_t *imgdata) {
  log_trace("imgdata_free: %s", imgdata->path);
  if (imgdata) {
    if (imgdata->active > 0) {
      log_warn("imgdata_free: called for \"%s\" while still active: %d",
               imgdata->path, imgdata->active);
    }
    if (imgdata->img) {
      free(imgdata->img);
    }
    free(imgdata);
  }
}

void imgdata_release(imgdata_t *imgdata) {
  if (!imgdata) {
    return;
  }
#ifdef USE_HASHMAP_C
  hashmap_delete(imgdatamap, (void *)imgdata);
#else
  imgdata_free(imgdata);
#endif
}

imgdata_t *imgdata_get(const char *path) {
  imgdata_init();
  imgdata_t *imgdata = get_entry(path);
  if (!imgdata) {
    imgdata = imgdata_create(path);
    set_entry(imgdata);
  }
  return imgdata;
}

size_t imgdata_read_data(imgdata_t *imgdata, char *buf, size_t size,
                         off_t offset) {
  size_t length = imgdata->size;
  if ((size_t)offset > length) {
    log_error("imgdata_read_data: we're off by %llu, returning 0",
              offset - length);
    return 0;
  }
  if ((size_t)offset + size > length) {
    size = length - (size_t)offset;
  }
  memcpy(buf, imgdata->img + offset, size);
  log_debug("imgdata_read_data: %s %zu %lld %zu", imgdata->path, size, offset,
            length);
  return size;
}
