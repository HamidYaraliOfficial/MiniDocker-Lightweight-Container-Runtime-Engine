#ifndef MD_COMMON_H
#define MD_COMMON_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <time.h>

#define MD_VERSION "1.0.0"
#define MD_ROOT "/var/lib/minidocker"
#define MD_CONTAINERS_DIR MD_ROOT "/containers"
#define MD_IMAGES_DIR MD_ROOT "/images"
#define MD_LOGS_DIR MD_ROOT "/logs"
#define MD_CGROUP_ROOT "/sys/fs/cgroup/minidocker"
#define MD_MAX_PATH 4096
#define MD_MAX_NAME 256
#define MD_MAX_LINE 1024

typedef enum {
    MD_OK = 0,
    MD_ERR_GENERIC = -1,
    MD_ERR_NOMEM = -2,
    MD_ERR_IO = -3,
    MD_ERR_PERM = -4,
    MD_ERR_NOTFOUND = -5,
    MD_ERR_EXISTS = -6,
    MD_ERR_SYSCALL = -7,
    MD_ERR_ARGS = -8
} md_status_t;

typedef enum {
    MD_STATE_CREATED = 0,
    MD_STATE_RUNNING,
    MD_STATE_STOPPED,
    MD_STATE_PAUSED,
    MD_STATE_EXITED,
    MD_STATE_UNKNOWN
} md_state_t;

void md_log_info(const char *fmt, ...);
void md_log_warn(const char *fmt, ...);
void md_log_error(const char *fmt, ...);
void md_log_debug(const char *fmt, ...);
int md_mkdir_p(const char *path, int mode);
long md_now_ms(void);
const char *md_state_str(md_state_t st);
int md_str_ends_with(const char *s, const char *suffix);

#endif
