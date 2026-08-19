#include "../include/logs.h"
#include "../include/common.h"
#include <fcntl.h>
#include <sys/stat.h>

int logs_get_path(const char *id, char *out, size_t len) {
    snprintf(out, len, "%s/%s.log", MD_LOGS_DIR, id);
    return MD_OK;
}

int logs_init(const char *id) {
    md_mkdir_p(MD_LOGS_DIR, 0755);
    char path[MD_MAX_PATH];
    logs_get_path(id, path, sizeof(path));
    FILE *f = fopen(path, "a");
    if (!f) return MD_ERR_IO;
    fclose(f);
    return MD_OK;
}

int logs_write(const char *id, const char *stream, const char *line) {
    char path[MD_MAX_PATH];
    logs_get_path(id, path, sizeof(path));
    FILE *f = fopen(path, "a");
    if (!f) return MD_ERR_IO;
    time_t t = time(NULL);
    struct tm tmv;
    localtime_r(&t, &tmv);
    char tbuf[32];
    strftime(tbuf, sizeof(tbuf), "%Y-%m-%dT%H:%M:%S", &tmv);
    fprintf(f, "%s [%s] %s\n", tbuf, stream, line);
    fclose(f);
    return MD_OK;
}

int logs_redirect_fds(const char *id, int *out_fd, int *err_fd) {
    char path[MD_MAX_PATH];
    logs_get_path(id, path, sizeof(path));
    int fd = open(path, O_CREAT | O_WRONLY | O_APPEND, 0644);
    if (fd < 0) return MD_ERR_IO;
    *out_fd = fd;
    *err_fd = fd;
    return MD_OK;
}

int logs_tail(const char *id, int n, int follow) {
    char path[MD_MAX_PATH];
    logs_get_path(id, path, sizeof(path));

    char cmd[MD_MAX_PATH + 32];
    if (follow)
        snprintf(cmd, sizeof(cmd), "tail -n %d -f '%s'", n, path);
    else
        snprintf(cmd, sizeof(cmd), "tail -n %d '%s'", n, path);
    return system(cmd);
}

int logs_clear(const char *id) {
    char path[MD_MAX_PATH];
    logs_get_path(id, path, sizeof(path));
    FILE *f = fopen(path, "w");
    if (!f) return MD_ERR_IO;
    fclose(f);
    return MD_OK;
}
