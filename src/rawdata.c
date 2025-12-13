#include <MagickWand/MagickWand.h>
#include <libexif/exif-data.h>
#include <ctype.h> 
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <fcntl.h>
#include <libraw/libraw.h>

#include "rawdata.h"
#include "exiv2/exiv2_wrapper.h"
#include "rxi_log.h"

#define ORIENT_NORMAL 1
#define ORIENT_R0TATE 3
#define ORIENT_CW     6 
#define ORIENT_CCW    8

#define HASH_MAX 1024
//
// Create thumbnail using MagickWand (memory → memory)
//
unsigned char* create_thumbnail(libraw_data_t *lrd, const unsigned char *jpeg_buf, 
  size_t jpeg_len,size_t thumb_px, size_t *thumb_out_len) {

  MagickWand *thumb_wand = NULL;
  unsigned char *output_buffer = NULL;

  MagickWandGenesis();
  thumb_wand = NewMagickWand();

  if (!thumb_wand) {
    log_error("Could not create MagickWand.");
    return NULL;
  }
  MagickReadImageBlob(thumb_wand, jpeg_buf, jpeg_len);
  MagickSetImageOrientation(thumb_wand, raw_get_orientation(lrd));

  MagickAutoOrientImage(thumb_wand);
  MagickThumbnailImage(thumb_wand, thumb_px, thumb_px);
  MagickSetImageFormat(thumb_wand, "JPEG");
  MagickSetImageCompressionQuality(thumb_wand, 75);
  MagickSetSamplingFactors(thumb_wand, 3, (const double[]) {2.0, 1.0, 1.0}); 

  // 2. Explicitly set the compression type
  MagickSetImageCompression(thumb_wand, JPEGCompression);
  MagickSetImageCompressionQuality(thumb_wand, 90);

  MagickSetImageUnits(thumb_wand, PixelsPerInchResolution);    
  MagickSetImageResolution(thumb_wand, 75.0, 75.0);
  MagickSetImageColorspace(thumb_wand, sRGBColorspace);

  unsigned char *wand_blob = MagickGetImageBlob(thumb_wand, thumb_out_len);

  if (!wand_blob || *thumb_out_len == 0) {
    log_error("Failed to write output JPEG blob.");
  }
  else {
    // We don't want to interfere with MagickWand memory management
    // copy blob over to new buffer
    output_buffer = malloc(*thumb_out_len);
    if (output_buffer) {
      memcpy(output_buffer, wand_blob, *thumb_out_len);
    }
  }

   // 7. Cleanup Resources
  if (thumb_wand) {
    DestroyMagickWand(thumb_wand);
  }
  MagickRelinquishMemory(wand_blob);
  MagickWandTerminus();

  return output_buffer;
}

unsigned char *process_img_in_memory(const unsigned char *input_buffer, size_t input_size, 
  const unsigned char *exif_data, size_t exif_size, int orientation,
  unsigned long *output_size) {

  MagickWandGenesis();
  MagickWand *image_wand = NULL;
  unsigned char *output_buffer = NULL;
  unsigned char *wand_blob = NULL;  

  *output_size = 0;

  image_wand = NewMagickWand();

  if (!image_wand) {
    log_error("Could not create MagickWand.");
    goto cleanup;
  }

  // 2. Read the Input JPEG Buffer
  if (MagickReadImageBlob(image_wand, input_buffer, input_size) ==
      MagickFalse) {
    log_error("Failed to read JPEG from buffer.");
    goto cleanup;
  }

  // 3. Serialize EXIF Data using LibExif
  if (exif_data) {
    // MagickWand handles the insertion of the APP1 marker and segment length.
    // The profile name "exif" is the convention for the APP1 segment.
    if (MagickSetImageProfile(image_wand, "exif",(const unsigned char *)exif_data, exif_size) == MagickFalse) {
      log_error("Failed to set EXIF profile.");
      goto cleanup;
    }
  }

  // 5. Set Output Format and Quality (Optional, but recommended)
  MagickSetImageFormat(image_wand, "JPEG");
  // 1. Force 4:2:0 Subsampling (Maximum file size reduction)
  MagickSetSamplingFactors(image_wand, 3, (const double[]){2.0, 1.0, 1.0});

  // 2. Explicitly set the compression type
  MagickSetImageCompression(image_wand, JPEGCompression);
  MagickSetImageCompressionQuality(image_wand, 90);
  MagickSetImageOrientation(image_wand, orientation);

  MagickSetImageUnits(image_wand, PixelsPerInchResolution);
  MagickSetImageResolution(image_wand, 75.0, 75.0);
  MagickSetImageColorspace(image_wand, sRGBColorspace);
  // 6. Write the Modified Image to the Output Buffer
  // MagickGetImageBlob returns a dynamically allocated buffer.
  wand_blob = (unsigned char *)MagickGetImageBlob(image_wand, output_size);

  if (!*wand_blob || *output_size == 0) {
    log_error("Failed to write output JPEG blob.");
    goto cleanup;
  }
  // We don't want to interfere with MagickWand memory management
  // copy blob over to new buffer
  output_buffer = malloc(*output_size);
  if (output_buffer) {
    memcpy(output_buffer, wand_blob, *output_size);
  }

cleanup:
  // 7. Cleanup Resources
  if (image_wand) {
    DestroyMagickWand(image_wand);
  }
  MagickRelinquishMemory(wand_blob);
  MagickWandTerminus();

  return output_buffer;
}

long raw_get_width(libraw_data_t *lrd) {
  return 
  lrd->thumbnail.twidth;
}

long raw_get_height(libraw_data_t *lrd) {
  return lrd->thumbnail.theight;
}

// Function to translate LibRaw's flip code to the EXIF Orientation Tag value
short raw_get_orientation(libraw_data_t *lrd) {
  if (!lrd) {
    return 1;
  }
  switch (lrd->sizes.flip) {
    case 0:  return ORIENT_NORMAL; // Normal
    case 3:  return ORIENT_R0TATE; // Rotate 180
    case 5:  return ORIENT_CCW; // Rotate 270 CW (90 CCW)
    case 6:  return ORIENT_CW; // Rotate 90 CW
    default: return ORIENT_NORMAL; // Default to normal if unknown
  }
}

short raw_get_color_space(libraw_data_t *lrd) {

  if (lrd) {
    return lrd->makernotes.common.ColorSpace;
  }
  return LIBRAW_COLORSPACE_sRGB;
}

unsigned char *add_exif_info_to_jpeg(libraw_data_t *lrd, unsigned long *output_size) {

  const unsigned char *input_img = (unsigned char*)lrd->thumbnail.thumb;
  unsigned long input_size = lrd->thumbnail.tlength;
  unsigned long thumb_size;
  unsigned char *thumb_img = create_thumbnail(lrd, input_img, input_size, 200, &thumb_size);
  unsigned char *output_img = NULL; 

  ExifTagValues tvs = {
  .orientation = raw_get_orientation(lrd),
  .xres = 72,
  .yres = 72,
  .res_unit = RES_UNIT_INCH,
  .color_space = raw_get_color_space(lrd),
  .width = raw_get_width(lrd),
  .height = raw_get_height(lrd)
  };

  output_img = exiv2_attach_thumbnail(tvs, input_img, input_size, 
    thumb_img, thumb_size, output_size);
  return output_img;
}

unsigned char *raw_read(const char *path, int load, size_t *size) {
  log_debug("raw_read: read \"%s\" %s", path, load ? "(and load)" : "");
  libraw_data_t *lrd = libraw_init(0);
  *size = 0;
  unsigned char *img = NULL;
  int res = libraw_open_file(lrd, path);
	if (res == 0) {
    if (load) {
      res = libraw_unpack_thumb(lrd);
      if (res == 0) {
        img = add_exif_info_to_jpeg(lrd, size);
      }
    }
    else {
      *size = lrd->thumbnail.tlength;
    }
  }
  libraw_close(lrd);
  return img;
}

unsigned char *raw_open(const char *path, size_t *size) {
  return raw_read(path, 1, size);
}

size_t raw_peek(const char *path) {
  size_t size;
  (void) raw_read(path, 0, &size);
  return size;
}