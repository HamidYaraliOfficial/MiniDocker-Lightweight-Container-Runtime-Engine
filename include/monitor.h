#ifndef MD_MONITOR_H
#define MD_MONITOR_H

#include "common.h"

typedef struct {
    char id[64];
    char name[MD_MAX_NAME];
    md_state_t state;
    long mem_used_kb;
    long mem_limit_kb;
    double cpu_pct;
    double disk_used_mb;
    double disk_limit_mb;
    long uptime_sec;
    int pid;
    int restart_count;
} md_stat_row_t;

int monitor_snapshot(md_stat_row_t **out, int *count);
int monitor_watch_loop(int interval_sec, int iterations);
int monitor_healthcheck(const char *id);
int monitor_free_rows(md_stat_row_t *rows);

#endif
