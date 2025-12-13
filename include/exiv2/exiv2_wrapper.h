/*
 * exiv2_wrapper.h - C API wrapper for Exiv2 thumbnail operations
 */
#ifndef EXIV2_WRAPPER_H
#define EXIV2_WRAPPER_H

#include <stddef.h>

typedef struct {
    short orientation;
    short xres;
    short yres;
    short res_unit;
    short color_space;
    long width;
    long height;
} ExifTagValues;

#ifdef __cplusplus
extern "C" {
#endif

unsigned char *exiv2_attach_thumbnail(
    ExifTagValues tagvals,
    const unsigned char *image_buffer,
    size_t image_size,
    const unsigned char* thumb_buffer, 
    size_t thumb_size,
    size_t *output_size);
       
#ifdef __cplusplus
}
#endif

#endif /* EXIV2_WRAPPER_H */

