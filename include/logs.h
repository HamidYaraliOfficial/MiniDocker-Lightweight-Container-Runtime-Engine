#ifndef MD_LOGS_H
#define MD_LOGS_H

#include "common.h"

int logs_init(const char *id);
int logs_get_path(const char *id, char *out, size_t len);
int logs_write(const char *id, const char *stream, const char *line);
int logs_tail(const char *id, int n, int follow);
int logs_clear(const char *id);
int logs_redirect_fds(const char *id, int *out_fd, int *err_fd);

#endif
