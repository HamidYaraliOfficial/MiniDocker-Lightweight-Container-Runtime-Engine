#ifndef MD_IMAGE_H
#define MD_IMAGE_H

#include "common.h"

typedef struct {
    char name[MD_MAX_NAME];
    char tag[64];
    char base_path[MD_MAX_PATH];
    char id[64];
    long size_kb;
    long created_at;
    char build_steps[4096]; /* newline separated RUN/COPY/ENV steps */
} md_image_t;

int image_build_from_dockerfile(const char *dockerfile_path, const char *name, const char *tag);
int image_build_from_rootfs_dir(const char *src_dir, const char *name, const char *tag);
int image_import_tar(const char *tar_path, const char *name, const char *tag);
int image_export_tar(const char *name, const char *tag, const char *out_tar);
int image_remove(const char *name, const char *tag);
int image_list(md_image_t **out, int *count);
int image_get_rootfs_path(const char *name, const char *tag, char *out, size_t len);
int image_run_step(const char *rootfs, const char *step_line);

#endif
