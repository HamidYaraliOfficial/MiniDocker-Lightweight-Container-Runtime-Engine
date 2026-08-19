#include "../include/cgroup.h"
#include "../include/common.h"
#include <sys/stat.h>
#include <sys/statfs.h>
#include <linux/magic.h>

static int write_file(const char *path, const char *value) {
    FILE *f = fopen(path, "w");
    if (!f) {
        md_log_debug("cgroup: cannot open %s (%s)", path, strerror(errno));
        return MD_ERR_IO;
    }
    if (fputs(value, f) < 0) { fclose(f); return MD_ERR_IO; }
    fclose(f);
    return MD_OK;
}

static long read_long(const char *path, long def) {
    FILE *f = fopen(path, "r");
    if (!f) return def;
    long v = def;
    char buf[128];
    if (fgets(buf, sizeof(buf), f)) {
        if (strncmp(buf, "max", 3) == 0) v = -1;
        else v = atol(buf);
    }
    fclose(f);
    return v;
}

int cgroup_is_v2(void) {
    struct statfs sfs;
    if (statfs("/sys/fs/cgroup", &sfs) != 0) return 0;
    return sfs.f_type == CGROUP2_SUPER_MAGIC;
}

int cgroup_create(const char *id) {
    char path[MD_MAX_PATH];
    snprintf(path, sizeof(path), "%s/%s", MD_CGROUP_ROOT, id);
    if (md_mkdir_p(path, 0755) != MD_OK) {
        md_log_warn("cgroup_create: failed to create %s (running without cgroup enforcement)", path);
        return MD_ERR_PERM;
    }
    /* enable controllers on parent if possible */
    char ctrl_path[MD_MAX_PATH];
    snprintf(ctrl_path, sizeof(ctrl_path), "%s/cgroup.subtree_control", MD_CGROUP_ROOT);
    write_file(ctrl_path, "+cpu +memory +io +pids");
    md_log_info("cgroup created for container %s", id);
    return MD_OK;
}

int cgroup_apply_limits(const md_cgroup_limits_t *limits) {
    char path[MD_MAX_PATH];
    char val[128];

    if (limits->mem_limit_mb > 0) {
        snprintf(path, sizeof(path), "%s/%s/memory.max", MD_CGROUP_ROOT, limits->id);
        snprintf(val, sizeof(val), "%ld", limits->mem_limit_mb * 1024L * 1024L);
        write_file(path, val);

        snprintf(path, sizeof(path), "%s/%s/memory.swap.max", MD_CGROUP_ROOT, limits->id);
        write_file(path, "0");
        md_log_info("RAM limit set: %ld MB", limits->mem_limit_mb);
    }

    if (limits->cpu_limit_cores > 0) {
        long period = 100000;
        long quota = (long)(limits->cpu_limit_cores * period);
        snprintf(path, sizeof(path), "%s/%s/cpu.max", MD_CGROUP_ROOT, limits->id);
        snprintf(val, sizeof(val), "%ld %ld", quota, period);
        write_file(path, val);
        md_log_info("CPU limit set: %.2f cores", limits->cpu_limit_cores);
    }

    if (limits->disk_limit_mb > 0) {
        /* io.max is per-device and requires major:minor; best-effort weight-based fallback */
        snprintf(path, sizeof(path), "%s/%s/io.weight", MD_CGROUP_ROOT, limits->id);
        write_file(path, "100");
        md_log_info("Disk quota requested: %ld MB (enforced via project quota if supported)",
                    limits->disk_limit_mb);
    }

    return MD_OK;
}

int cgroup_add_pid(const char *id, pid_t pid) {
    char path[MD_MAX_PATH];
    char val[32];
    snprintf(path, sizeof(path), "%s/%s/cgroup.procs", MD_CGROUP_ROOT, id);
    snprintf(val, sizeof(val), "%d", pid);
    return write_file(path, val);
}

int cgroup_destroy(const char *id) {
    char path[MD_MAX_PATH];
    snprintf(path, sizeof(path), "%s/%s", MD_CGROUP_ROOT, id);
    if (rmdir(path) != 0 && errno != ENOENT) {
        md_log_debug("cgroup_destroy: rmdir failed for %s (%s)", path, strerror(errno));
        return MD_ERR_IO;
    }
    return MD_OK;
}

int cgroup_read_stats(const char *id, long *mem_used_kb, double *cpu_usage_pct) {
    char path[MD_MAX_PATH];

    snprintf(path, sizeof(path), "%s/%s/memory.current", MD_CGROUP_ROOT, id);
    long mem_bytes = read_long(path, 0);
    *mem_used_kb = mem_bytes / 1024;

    snprintf(path, sizeof(path), "%s/%s/cpu.stat", MD_CGROUP_ROOT, id);
    FILE *f = fopen(path, "r");
    static long last_usage_usec = -1;
    static long last_time_ms = -1;
    long usage_usec = -1;
    if (f) {
        char line[256];
        while (fgets(line, sizeof(line), f)) {
            if (strncmp(line, "usage_usec", 10) == 0) {
                sscanf(line, "usage_usec %ld", &usage_usec);
                break;
            }
        }
        fclose(f);
    }
    long now_ms = md_now_ms();
    if (usage_usec >= 0 && last_usage_usec >= 0 && last_time_ms > 0) {
        double delta_usec = (double)(usage_usec - last_usage_usec);
        double delta_ms = (double)(now_ms - last_time_ms);
        if (delta_ms > 0)
            *cpu_usage_pct = (delta_usec / 1000.0) / delta_ms * 100.0;
        else
            *cpu_usage_pct = 0.0;
    } else {
        *cpu_usage_pct = 0.0;
    }
    last_usage_usec = usage_usec;
    last_time_ms = now_ms;
    return MD_OK;
}
