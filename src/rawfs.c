/**
 * RAW photo filesystem (based on fuse) that shows raw photos as their embedded jpeg thumbnails
 * Tested with Canon CR2 (NEF, PEF, etc need some fixes)
 * Written by Anton Keks
 * Licensed under GPLv3
 */

#include "rxi_log.h"
#define FUSE_USE_VERSION 35

#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE
#endif

#ifdef HAVE_CONFIG_H
#include <config.h>
#endif

#ifdef linux
/* For pread()/pwrite() */
#define _XOPEN_SOURCE 500
#endif

#include <string.h>
#include <sys/errno.h>
#include <stdio.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stdlib.h>
#include <dirent.h>
#include <sys/time.h>

#include <signal.h>
#include <execinfo.h>
#include <unistd.h>

#include <fuse/fuse.h>
#include "imgdata.h"
#include "opts.h"
#include "path.h"

char *photos_path = NULL;

static int rawfs_getattr(const char *path, struct stat *stbuf) {
	char new_path[PATH_MAX];

  path = path_adjust(new_path, photos_path, path);

  if (lstat(path, stbuf)) {
    log_error("getattr: lstat failed for image \"%s\", ERROR: \"%s\"", path, strerror(errno));
    return -errno;
  }

  if (!path_is_image(path)) {
    return 0;
  }

  imgdata_t *imgdata = imgdata_get(path);

  log_trace("getattr for image \"%s\": ", path);

  if (S_ISREG(stbuf->st_mode)) {
    stbuf->st_size = imgdata_get_size(imgdata);
  }
  log_debug("getattr \"%s\", size: %zu", imgdata_get_path(imgdata), imgdata_get_size(imgdata));
	return 0;
}

static int rawfs_readlink(const char *path, char *buf, size_t size) {
	char new_path[PATH_MAX];
	path = path_adjust(new_path, photos_path, path);

	int res = readlink(path, buf, size - 1);
	if (res == -1)
    log_error("rawfs_readlink: readlink \"%s\" failed: %s", path, strerror(errno));
		return -errno;

	buf[res] = '\0';
	return 0;
}

static int rawfs_readdir(const char *dirpath, void *buf, fuse_fill_dir_t filler, off_t offset, struct fuse_file_info *fi) {
	char new_path[PATH_MAX];

  (void)offset;
  (void)fi;

	dirpath = path_adjust(new_path, photos_path, dirpath);
  log_trace("rawfs_readdir: \"%s\"", dirpath);

	DIR *dp = opendir(dirpath);
	if (dp == NULL)
		return -errno;

	struct stat st;
	memset(&st, 0, sizeof(st));

	struct dirent *de;
	while ((de = readdir(dp)) != NULL) {

 	  // 1. Get the name of the file in the real directory
    char *filename = de->d_name; 
    
    if (de->d_type != DT_DIR && path_is_image(filename)) {
      filename = path_set_img_path((char *)&new_path, de->d_name);
    }
  	
    st.st_ino = de->d_ino;
		st.st_mode = de->d_type << 12;
  
    log_trace("rawrs_readdir: add file \"%s/%s\"", dirpath, filename);
    if (filler(buf, filename, &st, 0)) {
      log_error("rawfs_readdir: filler failed for \"%s\"", filename);
      break;
    }
  }   
  closedir(dp);
  return 0;
}

// semantics?
static int rawfs_release(const char *path, struct fuse_file_info *fi) {
  char real_path[PATH_MAX];
 	path = path_adjust(real_path, photos_path, path);
  if (path_is_image(path)) {
    log_debug("rawfs_release: \"%s\"", path);
    imgdata_close(imgdata_get(path));
    return 0;
  }
  return close(fi->fh);
}

static int rawfs_open(const char *path, struct fuse_file_info *fi) {
  char real_path[PATH_MAX];
 	path = path_adjust(real_path, photos_path, path);

  if (!path_is_image(path)) {
		int fd = open(path, fi->flags);
    if (fd == -1) {
      log_error("rawfs_open: open \"%s\" failed: \"%s\"", path, strerror(errno));
      return -errno;
    }
    else {
      fi->fh = fd;
      return 0;
    }
  }
  if (imgdata_open(path, fi->flags) != NULL) {
    return 0;
  }
  else {
    log_error("rawfs_open: imgdata_open \"%s\" failed", path);
    return -1;
  }
}

static int rawfs_read(const char *path, char *buf, size_t size, off_t offset, struct fuse_file_info *fi) {
  char real_path[PATH_MAX];
 	path = path_adjust(real_path, photos_path, path);
 	
  if (path_is_image(path)) {
    imgdata_t *imgdata = imgdata_get(path);
    log_debug("rawfs_read: read image \"%s\"", path);
    return imgdata_read_data(imgdata, buf, size, offset);
  }
  else {
    int fd = (int) fi->fh;
    return pread(fd, buf, size, offset);
  }
 }

static int rawfs_unlink(const char* path) {
  char real_path[PATH_MAX];
  path = path_adjust(real_path, photos_path, path);
  return unlink(path) == 0 ? 0 : -errno;
}

static int rawfs_rmdir(const char* path) {
  char real_path[PATH_MAX];
  path = path_adjust(real_path, photos_path, path);
  return rmdir(path) == 0 ? 0 : -errno;
}

static int rawfs_mkdir(const char* path, mode_t mode) {
  char real_path[PATH_MAX];
  path = path_adjust(real_path, photos_path, path);
  return mkdir(path, mode) == 0 ? 0 : -errno;
}

static int rawfs_rename(const char* from, const char* to) {
  char real_from[PATH_MAX], real_to[PATH_MAX];
  from = path_adjust(real_from, photos_path, from);
  to = path_adjust(real_to, photos_path, to);
  return rename(from, to) == 0 ? 0 : -errno;
}

static int rawfs_symlink(const char *from, const char *to) {
  char real_from[PATH_MAX], real_to[PATH_MAX];
  from = path_adjust(real_from, photos_path, from);
  to = path_adjust(real_to, photos_path, to);
  return symlink(from, to) == 0 ? 0 : -errno;
}

static struct fuse_operations rawfs_ops = {
	.getattr  = rawfs_getattr,
	.readlink = rawfs_readlink,
	.readdir  = rawfs_readdir,
	.open     = rawfs_open,
	.release  = rawfs_release,
	.read     = rawfs_read,
	.unlink   = rawfs_unlink,
	.rmdir    = rawfs_rmdir,
	.mkdir    = rawfs_mkdir,
	.rename	  = rawfs_rename,
	.symlink  = rawfs_symlink,
	.flag_nullpath_ok = 1
};

void crash_handler(int sig) {
  void *array[10];
  size_t size;

  // get void*'s for all entries on the stack
  size = backtrace(array, 10);
	log_error("signal \"%s\" (%d):", strsignal(sig), sig);
  // print out all the frames to stderr
  log_error("signal %d:", sig);
  backtrace_symbols_fd(array, size, STDERR_FILENO);
	char **strings = backtrace_symbols(array, size);
	size_t i = 0;
	while (i < size) {
		fprintf(stderr,"%s\n", strings[i]);
		i++;
	}
  exit(1);
}

char *devfile = NULL;
/* default options */
static struct my_options rawfs_opts = { .log_level = LOG_WARN };
/* application options */

int main(int argc, char *argv[]) {
  signal(SIGSEGV, crash_handler);
  bool single_threaded_only = false;

  if (argc <= 1) {
    fprintf(stderr, "usage rawfs <source path> -s [-l <level>] <mount point>\n");
    return 0;
  }

  photos_path = realpath(argv[1], NULL); 
  if (photos_path == NULL) {
    perror("Failed to resolve source path");
    return 1;
  }
	fprintf(stderr, "Serving files in \"%s\"\n", photos_path);

  for (int i = 1; i < argc - 1; i++) {
    argv[i] = argv[i+1];
    if (strcmp(argv[i], "-s") == 0) {
      single_threaded_only = true;
    }
  }
  // The new argc is reduced by 1.
  argc--; 
  if (!single_threaded_only) {
    fprintf(stderr, "%s must run in single threaded mode, add flag -s!\n", argv[0]);
    return -1;
  }

  struct fuse_args fargs = FUSE_ARGS_INIT(argc, argv);
  
  if (fuse_opt_parse(&fargs, &rawfs_opts, rawfs_optspec, rawfs_opt_proc) == -1) {
    fprintf(stderr, "Failed to parse options\n");
    return 1;
  }
  // fuse_opt_add_arg(&fargs, "-s");
  // Assuming your code uses a global variable or context structure to store this path:
  // fprintf(stderr, "serving from source path \"%s\"\n", argv[1]);

 /* Example: print parsed value */
  printf("Log level = %s\n", log_level_string(rawfs_opts.log_level));   
  log_set_level(rawfs_opts.log_level);

  // 3. Adjust argc and argv to remove the source directory.
  // If the source directory was argv[1], shift all subsequent arguments left.
  // Example: shift argv[2] to argv[1], argv[3] to argv[2], etc.
  fprintf(stderr, "Running command \"%s\" ", argv[0]);
  for (int i = 1; i < fargs.argc; i++) {
    fprintf(stderr, "%s ", fargs.argv[i]);
  }
  fprintf(stderr, "\n");
  // 4. Call fuse_main with the corrected arguments.
  // The new argv list is: [./rawfs, -d, -f, /Users/michael/Applications/gerbera/rawfs]
  // fuse_main expects the mount point to be the last item.
  int ret = fuse_main(fargs.argc, fargs.argv, &rawfs_ops, NULL);
  fuse_opt_free_args(&fargs);
  return ret;
}
