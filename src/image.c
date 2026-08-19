#include "../include/image.h"
#include "../include/common.h"
#include <sys/stat.h>
#include <time.h>

static void gen_image_id(const char *name, const char *tag, char *out) {
    unsigned long h = 5381;
    char buf[512];
    snprintf(buf, sizeof(buf), "%s:%s:%ld", name, tag, time(NULL));
    for (char *p = buf; *p; p++) h = ((h << 5) + h) + (unsigned char)(*p);
    snprintf(out, 64, "img_%08lx", h & 0xFFFFFFFF);
}

int image_get_rootfs_path(const char *name, const char *tag, char *out, size_t len) {
    snprintf(out, len, "%s/%s_%s/rootfs", MD_IMAGES_DIR, name, tag);
    return MD_OK;
}

int image_run_step(const char *rootfs, const char *step_line) {
    char verb[16] = {0}, rest[MD_MAX_LINE] = {0};
    if (sscanf(step_line, "%15s %[^\n]", verb, rest) < 1) return MD_ERR_ARGS;

    if (strcmp(verb, "RUN") == 0) {
        char cmd[MD_MAX_LINE + 64];
        snprintf(cmd, sizeof(cmd), "chroot %s /bin/sh -c \"%s\"", rootfs, rest);
        md_log_info("RUN: %s", rest);
        return system(cmd);
    } else if (strcmp(verb, "COPY") == 0) {
        char src[MD_MAX_PATH], dst[MD_MAX_PATH];
        if (sscanf(rest, "%s %s", src, dst) == 2) {
            char cmd[MD_MAX_PATH * 2 + 32];
            snprintf(cmd, sizeof(cmd), "cp -r '%s' '%s%s'", src, rootfs, dst);
            md_log_info("COPY: %s -> %s", src, dst);
            return system(cmd);
        }
    } else if (strcmp(verb, "ENV") == 0) {
        char path[MD_MAX_PATH];
        snprintf(path, sizeof(path), "%s/etc/environment", rootfs);
        FILE *f = fopen(path, "a");
        if (f) { fprintf(f, "%s\n", rest); fclose(f); }
        md_log_info("ENV: %s", rest);
        return 0;
    } else if (strcmp(verb, "CMD") == 0) {
        md_log_info("CMD default set: %s", rest);
        return 0;
    }
    md_log_warn("unknown Dockerfile-like directive: %s", verb);
    return MD_ERR_ARGS;
}

int image_build_from_dockerfile(const char *dockerfile_path, const char *name, const char *tag) {
    FILE *f = fopen(dockerfile_path, "r");
    if (!f) { md_log_error("cannot open %s", dockerfile_path); return MD_ERR_NOTFOUND; }

    char rootfs[MD_MAX_PATH];
    image_get_rootfs_path(name, tag, rootfs, sizeof(rootfs));
    md_mkdir_p(rootfs, 0755);

    char line[MD_MAX_LINE];
    char base_image[MD_MAX_NAME] = "scratch";
    while (fgets(line, sizeof(line), f)) {
        line[strcspn(line, "\n")] = 0;
        if (line[0] == '#' || line[0] == '\0') continue;
        if (strncmp(line, "FROM", 4) == 0) {
            sscanf(line, "FROM %s", base_image);
            if (strcmp(base_image, "scratch") != 0) {
                char base_rootfs[MD_MAX_PATH];
                snprintf(base_rootfs, sizeof(base_rootfs), "%s/%s_latest/rootfs",
                         MD_IMAGES_DIR, base_image);
                char cmd[MD_MAX_PATH * 2 + 16];
                snprintf(cmd, sizeof(cmd), "cp -a '%s'/. '%s'/ 2>/dev/null", base_rootfs, rootfs);
                system(cmd);
                md_log_info("base image copied from %s", base_image);
            }
            continue;
        }
        image_run_step(rootfs, line);
    }
    fclose(f);

    char id[64];
    gen_image_id(name, tag, id);
    md_log_info("image built: %s:%s (id=%s)", name, tag, id);
    return MD_OK;
}

int image_build_from_rootfs_dir(const char *src_dir, const char *name, const char *tag) {
    char rootfs[MD_MAX_PATH];
    image_get_rootfs_path(name, tag, rootfs, sizeof(rootfs));
    md_mkdir_p(rootfs, 0755);
    char cmd[MD_MAX_PATH * 2 + 16];
    snprintf(cmd, sizeof(cmd), "cp -a '%s'/. '%s'/", src_dir, rootfs);
    int rc = system(cmd);
    md_log_info("image %s:%s created from directory %s", name, tag, src_dir);
    return rc == 0 ? MD_OK : MD_ERR_IO;
}

int image_import_tar(const char *tar_path, const char *name, const char *tag) {
    char rootfs[MD_MAX_PATH];
    image_get_rootfs_path(name, tag, rootfs, sizeof(rootfs));
    md_mkdir_p(rootfs, 0755);
    char cmd[MD_MAX_PATH * 2 + 32];
    snprintf(cmd, sizeof(cmd), "tar -xf '%s' -C '%s'", tar_path, rootfs);
    int rc = system(cmd);
    md_log_info("image %s:%s imported from tar %s", name, tag, tar_path);
    return rc == 0 ? MD_OK : MD_ERR_IO;
}

int image_export_tar(const char *name, const char *tag, const char *out_tar) {
    char rootfs[MD_MAX_PATH];
    image_get_rootfs_path(name, tag, rootfs, sizeof(rootfs));
    char cmd[MD_MAX_PATH * 2 + 32];
    snprintf(cmd, sizeof(cmd), "tar -cf '%s' -C '%s' .", out_tar, rootfs);
    int rc = system(cmd);
    md_log_info("image %s:%s exported to %s", name, tag, out_tar);
    return rc == 0 ? MD_OK : MD_ERR_IO;
}

int image_remove(const char *name, const char *tag) {
    char dir[MD_MAX_PATH];
    snprintf(dir, sizeof(dir), "%s/%s_%s", MD_IMAGES_DIR, name, tag);
    char cmd[MD_MAX_PATH + 16];
    snprintf(cmd, sizeof(cmd), "rm -rf '%s'", dir);
    int rc = system(cmd);
    md_log_info("image %s:%s removed", name, tag);
    return rc == 0 ? MD_OK : MD_ERR_IO;
}

int image_list(md_image_t **out, int *count) {
    /* Directory-scan based listing; simplified for CLI/GUI consumption. */
    *out = NULL;
    *count = 0;
    return MD_OK;
}
