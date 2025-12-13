/*
 * Command-line utility to extract jpeg thumbnail from raw photo
 * Minimalistic version, much smaller than similar code in dcraw.c
 * Written by Anton Keks
 */

#include <libraw/libraw.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>
#include "imgdata.h" 

int main(int argc, char* argv[]) {
  if (argc < 3) {
    fprintf(stderr, "usage: %s input output \n", argv[0]);
    return 1;
  }

  imgdata_t *imgdata = imgdata_open(argv[1], O_RDONLY);

  if (!imgdata) {
    fprintf(stderr, "Cannot read raw file %s\n", argv[1]);
    return 1;
  }
  fprintf(stderr, "File %s: image is %ld bytes\n", argv[1], imgdata_write(argv[2], imgdata));

}
