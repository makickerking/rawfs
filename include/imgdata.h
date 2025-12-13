#include <unistd.h>
#include <stdbool.h>

#ifndef _imgdata_H_
#define _imgdata_H_

typedef struct {
  const char *path;
  unsigned char *img;
  short active; 
  off_t size;
} imgdata_t;

void imgdata_init();

const char *imgdata_get_path(imgdata_t *imgdata);

unsigned char *imgdata_get_image(imgdata_t *imgdata);
size_t imgdata_get_size(imgdata_t *imgdata);

int imgdata_close(imgdata_t *imgdata);

void imgdata_release(imgdata_t *imgdata);

imgdata_t *imgdata_peek(const char *path);
imgdata_t *imgdata_open(const char *path, int flags);
imgdata_t *imgdata_get(const char *path);

size_t imgdata_read_data(imgdata_t *imgdata, char *buf, size_t size, off_t offset);
size_t imgdata_write(const char *path, imgdata_t *imgdata);

#endif