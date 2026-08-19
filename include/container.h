#ifndef MD_CONTAINER_H
#define MD_CONTAINER_H

#include "common.h"

typedef struct {
    char id[64];
    char name[MD_MAX_NAME];
    char image[MD_MAX_NAME];
    char rootfs[MD_MAX_PATH];
    char command[MD_MAX_LINE];
    char hostname[256];

    /* resource limits */
    long mem_limit_mb;      /* RAM limit in MB, 0 = unlimited */
    double cpu_limit_cores; /* CPU cores, 0 = unlimited */
    long disk_limit_mb;     /* Disk quota in MB, 0 = unlimited */

    /* network */
    int net_enabled;
    char net_ip[64];
    char net_gateway[64];
    char net_bridge[64];

    /* runtime */
    pid_t pid;
    md_state_t state;
    long created_at;
    long started_at;
    int restart_policy;   /* 0=no,1=on-failure,2=always */
    int restart_count;
    int exit_code;

    /* mounts, comma separated host:container:mode entries */
    char mounts[2048];
} md_container_t;

int container_create(md_container_t *c);
int container_start(md_container_t *c);
int container_stop(md_container_t *c, int timeout_sec);
int container_remove(md_container_t *c);
int container_pause(md_container_t *c);
int container_resume(md_container_t *c);
int container_restart(md_container_t *c);
int container_load(const char *id_or_name, md_container_t *out);
int container_save(const md_container_t *c);
int container_list(md_container_t **out, int *count);
int container_exec(md_container_t *c, const char *cmd);
int container_child_entry(void *arg);
void container_gen_id(char *buf, size_t len);

#endif
