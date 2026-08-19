#ifndef MD_MOUNT_NS_H
#define MD_MOUNT_NS_H

#include "common.h"

typedef struct {
    char host_path[MD_MAX_PATH];
    char container_path[MD_MAX_PATH];
    int readonly;
} md_mount_entry_t;

int mount_setup_rootfs(const char *rootfs, const char *lower_image_dir, const char *work_dir);
int mount_pivot_root(const char *rootfs);
int mount_bind_extra(md_mount_entry_t *entries, int count, const char *rootfs);
int mount_setup_proc_sys_dev(const char *rootfs);
int mount_teardown(const char *rootfs);
int mount_parse_spec(const char *spec, md_mount_entry_t *entries, int max_entries);
int mount_apply_disk_quota(const char *rootfs, long limit_mb);

#endif
