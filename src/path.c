
#include <ctype.h>
#include <limits.h>
#include <stddef.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#include "rxi_log.h"

#define PATH_IMG_EXT ".jpg"
#define PATH_IMG_SUFFIX_LEN strlen(PATH_IMG_EXT)

static const char *raw_suffixes[] = {
    ".3fr", ".ari", ".arw", ".cr2", ".cr3", ".crw", ".cap", ".cii", ".cine",
    ".cs1", ".dcr", ".dcs", ".dng", ".drf", ".erf", ".fff", ".gpr", ".iiq",
    ".k25", ".kdc", ".mdc", ".mef", ".mos", ".mrw", ".nef", ".nrw", ".obm",
    ".orf", ".pef", ".ptx", ".pxn", ".r3d", ".raf", ".raw", ".rdc", ".rw2",
    ".rwz", ".sr2", ".srf", ".srw", ".x3f"};

// raw suffixes + ".jpg"
static const char *img_suffixes[] = {
    ".3fr.jpg", ".ari.jpg", ".arw.jpg",  ".cr2.jpg", ".cr3.jpg", ".crw.jpg",
    ".cap.jpg", ".cii.jpg", ".cine.jpg", ".cs1.jpg", ".dcr.jpg", ".dcs.jpg",
    ".dng.jpg", ".drf.jpg", ".erf.jpg",  ".fff.jpg", ".gpr.jpg", ".iiq.jpg",
    ".k25.jpg", ".kdc.jpg", ".mdc.jpg",  ".mef.jpg", ".mos.jpg", ".mrw.jpg",
    ".nef.jpg", ".nrw.jpg", ".obm.jpg",  ".orf.jpg", ".pef.jpg", ".ptx.jpg",
    ".pxn.jpg", ".r3d.jpg", ".raf.jpg",  ".raw.jpg", ".rdc.jpg", ".rw2.jpg",
    ".rwz.jpg", ".sr2.jpg", ".srf.jpg",  ".srw.jpg", ".x3f.jpg"};

static const size_t num_suffixes =
    sizeof(raw_suffixes) / sizeof(raw_suffixes[0]);

int path_ends_with(const char *s, const char *ending) {
  size_t slen = strlen(s);
  size_t elen = strlen(ending);
  if (elen == 0 || slen == 0) {
    return 0;
  }
  if (elen > slen) {
    return 0;
  }
  const char *subs = s + slen - elen;

  for (size_t i = 0; i <= elen; i++) {
    if (tolower(subs[i]) != tolower(ending[i])) {
      return 0;
    }
  }
  return 1;
}

int path_is_image(const char *path) {
  for (int i = 0; i < num_suffixes; i++) {
    if (path_ends_with(path, raw_suffixes[i])) {
      return 1;
    }
  }
  return 0;
}

int is_supported(const char *path) {
  for (int i = 0; i < num_suffixes; i++) {
		if (path_ends_with(path, img_suffixes[i])) {
			return 1;
		}
  }
	return 0;
}

char *path_adjust(char *dest, const char *prefix, const char *path) {
  if (path[0] == '/' && prefix) {
    snprintf(dest, PATH_MAX, "%s%s", prefix, path);
  } else {
    snprintf(dest, PATH_MAX, "%s", path);
  }

  if (is_supported(path)) {
    dest[strlen(dest) - PATH_IMG_SUFFIX_LEN] = 0;
  }
	log_debug("path_adjust: \"%s\" --> \"%s\"", path, dest);
  return dest;
}

char *path_set_img_path(char *dest, const char *path) {
  snprintf(dest, PATH_MAX, "%s%s", path, PATH_IMG_EXT);
  return dest;
}
