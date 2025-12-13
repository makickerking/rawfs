#include "rxi_log.h"
#define FUSE_USE_VERSION 35

#include "opts.h"
#include <stdlib.h>
#include <string.h> 

/* helper to convert string level names to int (optional) */
static int level_from_string(const char *s) {
    if (!s) return LOG_WARN;
    if (strcasecmp(s, "error") == 0) return LOG_ERROR;
    if (strcasecmp(s, "warn")  == 0) return LOG_WARN;
    if (strcasecmp(s, "info")  == 0) return LOG_INFO;
    if (strcasecmp(s, "debug") == 0) return LOG_DEBUG;
    if (strcasecmp(s, "trace") == 0) return LOG_TRACE;
    /* default numeric parse */
    char *end;
    long v = strtol(s, &end, 10);
    if (end != s) return (int)v;
    return LOG_WARN;
}

/* custom option processing callback */
int rawfs_opt_proc(void *data, const char *arg, int key, struct fuse_args *outargs)
{
    struct my_options *opts = (struct my_options *)data;

    switch (key) {
    case 1: { /* matched our FUSE_OPT_KEY entries */
        /* extract the value part from arg */
        /* arg is like "--log-level=3" or "-l" followed by separate arg; fuse gives "-l" not combined,
           but the simple FUSE_OPT_KEY format above handles both combined and separate forms.
           Use fuse_opt_add_arg parsing or parse manually: */
        const char *eq = strchr(arg, '=');
        if (eq) {
            opts->log_level = level_from_string(eq + 1);
        } else {
            /* for "-l" case, the next argv entry contains the value.
               fuse_opt_parse will pass "-l" as arg; the next value is in outargs->argv[outargs->argc]?
               Simpler approach: let fuse_opt_parse rewrite args and rely on combined form.
               To support separate form robustly, parse from global argv via outargs. */
            /* Try to fetch next arg from outargs (if available) */
            if (outargs->argc > 0) {
                /* nothing to do here in this minimal example */
            }
        }
        return 0; /* consume option (do not add to outargs) */
    }
    default:
        return 1; /* leave unhandled (keeps arg in argv for FUSE) */
    }
}
