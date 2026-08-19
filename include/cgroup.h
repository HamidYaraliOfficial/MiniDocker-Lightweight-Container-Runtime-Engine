#ifndef MD_CGROUP_H
#define MD_CGROUP_H

#include "common.h"

typedef struct {
    char id[64];
    long mem_limit_mb;
    double cpu_limit_cores;
    long disk_limit_mb;
} md_cgroup_limits_t;

int cgroup_create(const char *id);
int cgroup_apply_limits(const md_cgroup_limits_t *limits);
int cgroup_add_pid(const char *id, pid_t pid);
int cgroup_destroy(const char *id);
int cgroup_read_stats(const char *id, long *mem_used_kb, double *cpu_usage_pct);
int cgroup_is_v2(void);

#endif
