#include "../include/common.h"
#include <stdarg.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/time.h>

static void md_log_generic(const char *level, const char *color, const char *fmt, va_list ap) {
    time_t t = time(NULL);
    struct tm tmv;
    localtime_r(&t, &tmv);
    char tbuf[32];
    strftime(tbuf, sizeof(tbuf), "%Y-%m-%d %H:%M:%S", &tmv);
    fprintf(stderr, "%s[%s] [%s] ", color, tbuf, level);
    vfprintf(stderr, fmt, ap);
    fprintf(stderr, "\033[0m\n");
}

void md_log_info(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    md_log_generic("INFO", "\033[0;32m", fmt, ap);
    va_end(ap);
}

void md_log_warn(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    md_log_generic("WARN", "\033[0;33m", fmt, ap);
    va_end(ap);
}

void md_log_error(const char *fmt, ...) {
    va_list ap; va_start(ap, fmt);
    md_log_generic("ERROR", "\033[0;31m", fmt, ap);
    va_end(ap);
}

void md_log_debug(const char *fmt, ...) {
    if (!getenv("MD_DEBUG")) return;
    va_list ap; va_start(ap, fmt);
    md_log_generic("DEBUG", "\033[0;36m", fmt, ap);
    va_end(ap);
}

int md_mkdir_p(const char *path, int mode) {
    char tmp[MD_MAX_PATH];
    char *p = NULL;
    size_t len;

    snprintf(tmp, sizeof(tmp), "%s", path);
    len = strlen(tmp);
    if (len == 0) return MD_ERR_ARGS;
    if (tmp[len - 1] == '/') tmp[len - 1] = 0;

    for (p = tmp + 1; *p; p++) {
        if (*p == '/') {
            *p = 0;
            if (mkdir(tmp, mode) != 0 && errno != EEXIST) return MD_ERR_IO;
            *p = '/';
        }
    }
    if (mkdir(tmp, mode) != 0 && errno != EEXIST) return MD_ERR_IO;
    return MD_OK;
}

long md_now_ms(void) {
    struct timeval tv;
    gettimeofday(&tv, NULL);
    return (long)tv.tv_sec * 1000L + tv.tv_usec / 1000L;
}

const char *md_state_str(md_state_t st) {
    switch (st) {
        case MD_STATE_CREATED: return "created";
        case MD_STATE_RUNNING: return "running";
        case MD_STATE_STOPPED: return "stopped";
        case MD_STATE_PAUSED:  return "paused";
        case MD_STATE_EXITED:  return "exited";
        default: return "unknown";
    }
}

int md_str_ends_with(const char *s, const char *suffix) {
    size_t ls = strlen(s), lf = strlen(suffix);
    if (lf > ls) return 0;
    return strcmp(s + ls - lf, suffix) == 0;
}
