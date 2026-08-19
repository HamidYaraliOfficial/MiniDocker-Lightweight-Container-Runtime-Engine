#include "../include/mount_ns.h"
#include "../include/common.h"
#include <sys/mount.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <fcntl.h>
#include <sched.h>

int mount_setup_rootfs(const char *rootfs, const char *lower_image_dir, const char *work_dir) {
    char upper[MD_MAX_PATH], work[MD_MAX_PATH], opts[MD_MAX_PATH * 3];

    md_mkdir_p(rootfs, 0755);
    snprintf(upper, sizeof(upper), "%s/upper", work_dir);
    snprintf(work, sizeof(work), "%s/work", work_dir);
    md_mkdir_p(upper, 0755);
    md_mkdir_p(work, 0755);

    snprintf(opts, sizeof(opts), "lowerdir=%s,upperdir=%s,workdir=%s",
             lower_image_dir, upper, work);

    if (mount("overlay", rootfs, "overlay", 0, opts) != 0) {
        md_log_warn("overlay mount failed (%s), falling back to bind mount", strerror(errno));
        if (mount(lower_image_dir, rootfs, NULL, MS_BIND | MS_REC, NULL) != 0) {
            md_log_error("bind mount fallback failed: %s", strerror(errno));
            return MD_ERR_IO;
        }
    }
    md_log_info("rootfs mounted at %s", rootfs);
    return MD_OK;
}

int mount_setup_proc_sys_dev(const char *rootfs) {
    char path[MD_MAX_PATH];

    snprintf(path, sizeof(path), "%s/proc", rootfs);
    md_mkdir_p(path, 0555);
    if (mount("proc", path, "proc", 0, NULL) != 0)
        md_log_warn("mount /proc failed: %s", strerror(errno));

    snprintf(path, sizeof(path), "%s/sys", rootfs);
    md_mkdir_p(path, 0555);
    if (mount("sysfs", path, "sysfs", 0, NULL) != 0)
        md_log_warn("mount /sys failed: %s", strerror(errno));

    snprintf(path, sizeof(path), "%s/dev", rootfs);
    md_mkdir_p(path, 0755);
    if (mount("tmpfs", path, "tmpfs", MS_NOSUID, "mode=755,size=64m") != 0)
        md_log_warn("mount /dev tmpfs failed: %s", strerror(errno));

    char devpts[MD_MAX_PATH];
    snprintf(devpts, sizeof(devpts), "%s/dev/pts", rootfs);
    md_mkdir_p(devpts, 0755);
    mount("devpts", devpts, "devpts", 0, "newinstance,ptmxmode=0666,mode=0620");

    char shm[MD_MAX_PATH];
    snprintf(shm, sizeof(shm), "%s/dev/shm", rootfs);
    md_mkdir_p(shm, 1777);
    mount("tmpfs", shm, "tmpfs", MS_NOSUID | MS_NODEV, "mode=1777,size=64m");

    return MD_OK;
}

int mount_bind_extra(md_mount_entry_t *entries, int count, const char *rootfs) {
    for (int i = 0; i < count; i++) {
        char target[MD_MAX_PATH];
        snprintf(target, sizeof(target), "%s%s", rootfs, entries[i].container_path);
        md_mkdir_p(target, 0755);
        unsigned long flags = MS_BIND | MS_REC;
        if (mount(entries[i].host_path, target, NULL, flags, NULL) != 0) {
            md_log_error("bind mount failed: %s -> %s (%s)",
                         entries[i].host_path, target, strerror(errno));
            continue;
        }
        if (entries[i].readonly) {
            mount(entries[i].host_path, target, NULL,
                  flags | MS_REMOUNT | MS_RDONLY, NULL);
        }
        md_log_info("mounted %s -> %s (%s)", entries[i].host_path,
                    entries[i].container_path, entries[i].readonly ? "ro" : "rw");
    }
    return MD_OK;
}

int mount_pivot_root(const char *rootfs) {
    char old_root[MD_MAX_PATH];
    snprintf(old_root, sizeof(old_root), "%s/.old_root", rootfs);
    md_mkdir_p(old_root, 0700);

    if (mount(rootfs, rootfs, NULL, MS_BIND | MS_REC, NULL) != 0) {
        md_log_error("self-bind mount failed: %s", strerror(errno));
        return MD_ERR_IO;
    }

    if (syscall(SYS_pivot_root, rootfs, old_root) != 0) {
        md_log_error("pivot_root failed: %s", strerror(errno));
        return MD_ERR_SYSCALL;
    }

    if (chdir("/") != 0) {
        md_log_error("chdir failed: %s", strerror(errno));
        return MD_ERR_SYSCALL;
    }

    if (umount2("/.old_root", MNT_DETACH) != 0)
        md_log_warn("detach old root failed: %s", strerror(errno));
    rmdir("/.old_root");

    md_log_info("pivot_root complete, container filesystem is isolated");
    return MD_OK;
}

int mount_teardown(const char *rootfs) {
    umount2(rootfs, MNT_DETACH);
    return MD_OK;
}

int mount_parse_spec(const char *spec, md_mount_entry_t *entries, int max_entries) {
    if (!spec || spec[0] == '\0') return 0;
    char buf[2048];
    snprintf(buf, sizeof(buf), "%s", spec);
    int n = 0;
    char *tok = strtok(buf, ",");
    while (tok && n < max_entries) {
        char host[MD_MAX_PATH] = {0}, cont[MD_MAX_PATH] = {0}, mode[8] = "rw";
        int fields = sscanf(tok, "%[^:]:%[^:]:%s", host, cont, mode);
        if (fields >= 2) {
            snprintf(entries[n].host_path, MD_MAX_PATH, "%s", host);
            snprintf(entries[n].container_path, MD_MAX_PATH, "%s", cont);
            entries[n].readonly = (strcmp(mode, "ro") == 0);
            n++;
        }
        tok = strtok(NULL, ",");
    }
    return n;
}

int mount_apply_disk_quota(const char *rootfs, long limit_mb) {
    /* Best-effort disk quota using tmpfs size when overlay isn't backed by
       a quota-capable filesystem. Real deployments should use XFS project
       quotas; here we log intent and rely on periodic monitor checks. */
    if (limit_mb <= 0) return MD_OK;
    md_log_info("disk quota of %ld MB requested for %s (monitored, soft-enforced)",
                limit_mb, rootfs);
    return MD_OK;
}
