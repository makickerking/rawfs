#ifndef _RAW_DATA_H
#define _RAW_DATA_H

#include <stdbool.h>
#include <unistd.h>
#include <stdarg.h>
#include <libraw/libraw.h>
#include "imgdata.h"

#define RES_UNIT_INCH 2
#define POS_CENTERED 1

long raw_get_width(libraw_data_t *lrd);
long raw_get_height(libraw_data_t *lrd);
short raw_get_orientation(libraw_data_t *lrd);
short raw_get_color_space(libraw_data_t *lrd);

unsigned char *raw_open(const char *path, size_t *size);
size_t raw_peek(const char *path);

#endif

