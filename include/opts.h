#ifndef OPTS_H_
#define OPTS_H_

#define FUSE_USE_VERSION 35
#include <fuse/fuse.h>
#include <fuse/fuse_opt.h>
#include "rxi_log.h"

/* application options */
struct my_options {
    int log_level;       /* default 0 */
};


/* option specification:
   - "--log-level=%d" matches --log-level=NUM
   - "-l %d" matches -l NUM
   - You can also accept names; below we map strings to ints manually. */
static const struct fuse_opt rawfs_optspec[] = {
    FUSE_OPT_KEY("--log-level=%d", 1),
    FUSE_OPT_KEY("-l %d", 1),
    FUSE_OPT_END
};

int rawfs_opt_proc(void *data, const char *arg, int key, struct fuse_args *outargs);
#endif
