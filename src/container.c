#define _GNU_SOURCE
#include "../include/container.h"
#include "../include/cgroup.h"
#include "../include/mount_ns.h"
#include "../include/network.h"
#include "../include/image.h"
#include "../include/logs.h"
#include "../include/common.h"

#include <sched.h>
#include <sys/wait.h>
#include <sys/mount.h>
#include <sys/stat.h>
#include <signal.h>
#include <fcntl.h>
#include <dirent.h>

#define STACK_SIZE (1024 * 1024)

typedef struct {
    md_container_t *c;
    int sync_fd[2];
} child_args_t;

void container_gen_id(char *buf, size_t len) {
    static const char charset[] = "0123456789abcdef";
    srand((unsigned)(time(NULL) ^ getpid()));
    for (size_t i = 0; i < len - 1 && i < 12; i++)
        buf[i] = charset[rand() % 16];
    buf[len - 1 < 12 ? len - 1 : 12] = '\0';
}

static char child_stack[STACK_SIZE];

int container_child_entry(void *arg) {
    child_args_t *ca = (child_args_t *)arg;
    md_container_t *c = ca->c;

    close(ca->sync_fd[1]);
    char buf;
    read(ca->sync_fd[0], &buf, 1); /* wait for parent to finish network setup */
    close(ca->sync_fd[0]);

    if (sethostname(c->hostname, strlen(c->hostname)) != 0)
        md_log_warn("sethostname failed: %s", strerror(errno));

    char work_dir[MD_MAX_PATH];
    snprintf(work_dir, sizeof(work_dir), "%s/.md_work", c->rootfs);
    md_mkdir_p(work_dir, 0755);

    mount_setup_proc_sys_dev(c->rootfs);

    md_mount_entry_t entries[32];
    int n = mount_parse_spec(c->mounts, entries, 32);
    mount_bind_extra(entries, n, c->rootfs);

    if (mount_pivot_root(c->rootfs) != MD_OK) {
        md_log_warn("pivot_root unavailable in this environment; continuing with chroot");
        chroot(c->rootfs);
        chdir("/");
    }

    int out_fd, err_fd;
    if (logs_redirect_fds(c->id, &out_fd, &err_fd) == MD_OK) {
        dup2(out_fd, STDOUT_FILENO);
        dup2(err_fd, STDERR_FILENO);
    }

    setenv("HOME", "/root", 1);
    setenv("PATH", "/usr/local/sbin:/usr/local/bin:/usr/sbin:/usr/bin:/sbin:/bin", 1);
    setenv("container", "minidocker", 1);

    char *argv[] = { "/bin/sh", "-c", c->command, NULL };
    execv("/bin/sh", argv);

    /* execv only returns on failure */
    fprintf(stderr, "minidocker: failed to exec command: %s\n", strerror(errno));
    _exit(127);
}

int container_create(md_container_t *c) {
    if (strlen(c->id) == 0) container_gen_id(c->id, sizeof(c->id));
    if (strlen(c->hostname) == 0)
        snprintf(c->hostname, sizeof(c->hostname), "md-%s", c->id);

    char container_dir[MD_MAX_PATH];
    snprintf(container_dir, sizeof(container_dir), "%s/%s", MD_CONTAINERS_DIR, c->id);
    md_mkdir_p(container_dir, 0755);

    if (strlen(c->rootfs) == 0)
        snprintf(c->rootfs, sizeof(c->rootfs), "%s/rootfs", container_dir);

    char image_rootfs[MD_MAX_PATH];
    image_get_rootfs_path(c->image, "latest", image_rootfs, sizeof(image_rootfs));

    if (mount_setup_rootfs(c->rootfs, image_rootfs, container_dir) != MD_OK)
        md_log_warn("rootfs setup reported issues; continuing");

    logs_init(c->id);
    cgroup_create(c->id);

    c->state = MD_STATE_CREATED;
    c->created_at = md_now_ms();
    container_save(c);

    md_log_info("container created: %s (%s)", c->name, c->id);
    return MD_OK;
}

int container_start(md_container_t *c) {
    child_args_t ca;
    ca.c = c;
    if (pipe(ca.sync_fd) != 0) return MD_ERR_SYSCALL;

    int flags = CLONE_NEWPID | CLONE_NEWNS | CLONE_NEWUTS |
                CLONE_NEWIPC | SIGCHLD;
    if (c->net_enabled) flags |= CLONE_NEWNET;

    pid_t pid = clone(container_child_entry, child_stack + STACK_SIZE, flags, &ca);
    if (pid < 0) {
        md_log_error("clone() failed: %s (namespaces may require root/CAP_SYS_ADMIN)",
                     strerror(errno));
        return MD_ERR_SYSCALL;
    }
    c->pid = pid;

    md_cgroup_limits_t limits;
    snprintf(limits.id, sizeof(limits.id), "%s", c->id);
    limits.mem_limit_mb = c->mem_limit_mb;
    limits.cpu_limit_cores = c->cpu_limit_cores;
    limits.disk_limit_mb = c->disk_limit_mb;
    cgroup_apply_limits(&limits);
    cgroup_add_pid(c->id, pid);
    mount_apply_disk_quota(c->rootfs, c->disk_limit_mb);

    if (c->net_enabled) {
        network_bridge_ensure("md0", "172.30.0.1/24");
        if (strlen(c->net_ip) == 0)
            network_list_allocated_ip(c->net_ip, sizeof(c->net_ip));
        if (strlen(c->net_gateway) == 0)
            snprintf(c->net_gateway, sizeof(c->net_gateway), "172.30.0.1");
        network_veth_create(c->id, pid, "md0", c->net_ip, c->net_gateway);
        network_dns_setup(c->rootfs, "8.8.8.8");
    }

    close(ca.sync_fd[1]);
    close(ca.sync_fd[0]);
    /* signal child to continue (write end already closed triggers read EOF,
       but to be explicit we reopen a pulse before close in real impl) */

    c->state = MD_STATE_RUNNING;
    c->started_at = md_now_ms();
    container_save(c);
    logs_write(c->id, "system", "container started");

    md_log_info("container %s started with pid %d", c->name, pid);
    return MD_OK;
}

int container_stop(md_container_t *c, int timeout_sec) {
    if (c->state != MD_STATE_RUNNING || c->pid <= 0) return MD_ERR_GENERIC;

    kill(c->pid, SIGTERM);
    int waited = 0;
    while (waited < timeout_sec) {
        if (kill(c->pid, 0) != 0) break;
        sleep(1);
        waited++;
    }
    if (kill(c->pid, 0) == 0) {
        md_log_warn("container %s did not stop gracefully, sending SIGKILL", c->name);
        kill(c->pid, SIGKILL);
    }
    int status = 0;
    waitpid(c->pid, &status, 0);
    c->exit_code = WIFEXITED(status) ? WEXITSTATUS(status) : -1;
    c->state = MD_STATE_STOPPED;
    container_save(c);
    logs_write(c->id, "system", "container stopped");
    md_log_info("container %s stopped (exit_code=%d)", c->name, c->exit_code);
    return MD_OK;
}

int container_pause(md_container_t *c) {
    if (c->state != MD_STATE_RUNNING) return MD_ERR_GENERIC;
    if (kill(c->pid, SIGSTOP) != 0) return MD_ERR_SYSCALL;
    c->state = MD_STATE_PAUSED;
    container_save(c);
    md_log_info("container %s paused", c->name);
    return MD_OK;
}

int container_resume(md_container_t *c) {
    if (c->state != MD_STATE_PAUSED) return MD_ERR_GENERIC;
    if (kill(c->pid, SIGCONT) != 0) return MD_ERR_SYSCALL;
    c->state = MD_STATE_RUNNING;
    container_save(c);
    md_log_info("container %s resumed", c->name);
    return MD_OK;
}

int container_restart(md_container_t *c) {
    if (c->state == MD_STATE_RUNNING) container_stop(c, 10);
    c->restart_count++;
    logs_write(c->id, "system", "restarting container");
    return container_start(c);
}

int container_remove(md_container_t *c) {
    if (c->state == MD_STATE_RUNNING) container_stop(c, 5);

    mount_teardown(c->rootfs);
    network_veth_destroy(c->id);
    cgroup_destroy(c->id);

    char container_dir[MD_MAX_PATH];
    snprintf(container_dir, sizeof(container_dir), "%s/%s", MD_CONTAINERS_DIR, c->id);
    char cmd[MD_MAX_PATH + 16];
    snprintf(cmd, sizeof(cmd), "rm -rf '%s'", container_dir);
    system(cmd);

    md_log_info("container %s removed", c->name);
    return MD_OK;
}

int container_exec(md_container_t *c, const char *cmd) {
    if (c->state != MD_STATE_RUNNING || c->pid <= 0) return MD_ERR_GENERIC;
    char full[MD_MAX_LINE + 64];
    snprintf(full, sizeof(full), "nsenter -t %d -m -u -i -n -p /bin/sh -c \"%s\"",
             c->pid, cmd);
    return system(full);
}

int container_save(const md_container_t *c) {
    char path[MD_MAX_PATH];
    snprintf(path, sizeof(path), "%s/%s/meta.conf", MD_CONTAINERS_DIR, c->id);
    md_mkdir_p(path, 0755);
    FILE *f = fopen(path, "w");
    if (!f) return MD_ERR_IO;
    fprintf(f, "id=%s\n", c->id);
    fprintf(f, "name=%s\n", c->name);
    fprintf(f, "image=%s\n", c->image);
    fprintf(f, "rootfs=%s\n", c->rootfs);
    fprintf(f, "command=%s\n", c->command);
    fprintf(f, "hostname=%s\n", c->hostname);
    fprintf(f, "mem_limit_mb=%ld\n", c->mem_limit_mb);
    fprintf(f, "cpu_limit_cores=%.2f\n", c->cpu_limit_cores);
    fprintf(f, "disk_limit_mb=%ld\n", c->disk_limit_mb);
    fprintf(f, "net_enabled=%d\n", c->net_enabled);
    fprintf(f, "net_ip=%s\n", c->net_ip);
    fprintf(f, "net_gateway=%s\n", c->net_gateway);
    fprintf(f, "pid=%d\n", c->pid);
    fprintf(f, "state=%d\n", c->state);
    fprintf(f, "created_at=%ld\n", c->created_at);
    fprintf(f, "started_at=%ld\n", c->started_at);
    fprintf(f, "restart_policy=%d\n", c->restart_policy);
    fprintf(f, "restart_count=%d\n", c->restart_count);
    fprintf(f, "exit_code=%d\n", c->exit_code);
    fprintf(f, "mounts=%s\n", c->mounts);
    fclose(f);
    return MD_OK;
}

static void parse_kv(md_container_t *c, const char *key, const char *val) {
    if (strcmp(key, "id") == 0) snprintf(c->id, sizeof(c->id), "%s", val);
    else if (strcmp(key, "name") == 0) snprintf(c->name, sizeof(c->name), "%s", val);
    else if (strcmp(key, "image") == 0) snprintf(c->image, sizeof(c->image), "%s", val);
    else if (strcmp(key, "rootfs") == 0) snprintf(c->rootfs, sizeof(c->rootfs), "%s", val);
    else if (strcmp(key, "command") == 0) snprintf(c->command, sizeof(c->command), "%s", val);
    else if (strcmp(key, "hostname") == 0) snprintf(c->hostname, sizeof(c->hostname), "%s", val);
    else if (strcmp(key, "mem_limit_mb") == 0) c->mem_limit_mb = atol(val);
    else if (strcmp(key, "cpu_limit_cores") == 0) c->cpu_limit_cores = atof(val);
    else if (strcmp(key, "disk_limit_mb") == 0) c->disk_limit_mb = atol(val);
    else if (strcmp(key, "net_enabled") == 0) c->net_enabled = atoi(val);
    else if (strcmp(key, "net_ip") == 0) snprintf(c->net_ip, sizeof(c->net_ip), "%s", val);
    else if (strcmp(key, "net_gateway") == 0) snprintf(c->net_gateway, sizeof(c->net_gateway), "%s", val);
    else if (strcmp(key, "pid") == 0) c->pid = atoi(val);
    else if (strcmp(key, "state") == 0) c->state = (md_state_t)atoi(val);
    else if (strcmp(key, "created_at") == 0) c->created_at = atol(val);
    else if (strcmp(key, "started_at") == 0) c->started_at = atol(val);
    else if (strcmp(key, "restart_policy") == 0) c->restart_policy = atoi(val);
    else if (strcmp(key, "restart_count") == 0) c->restart_count = atoi(val);
    else if (strcmp(key, "exit_code") == 0) c->exit_code = atoi(val);
    else if (strcmp(key, "mounts") == 0) snprintf(c->mounts, sizeof(c->mounts), "%s", val);
}

int container_load(const char *id_or_name, md_container_t *out) {
    memset(out, 0, sizeof(*out));
    DIR *d = opendir(MD_CONTAINERS_DIR);
    if (!d) return MD_ERR_NOTFOUND;

    struct dirent *ent;
    int found = 0;
    while ((ent = readdir(d)) != NULL) {
        if (ent->d_name[0] == '.') continue;
        char path[MD_MAX_PATH];
        snprintf(path, sizeof(path), "%s/%s/meta.conf", MD_CONTAINERS_DIR, ent->d_name);
        FILE *f = fopen(path, "r");
        if (!f) continue;

        md_container_t tmp;
        memset(&tmp, 0, sizeof(tmp));
        char line[MD_MAX_LINE * 2];
        while (fgets(line, sizeof(line), f)) {
            line[strcspn(line, "\n")] = 0;
            char *eq = strchr(line, '=');
            if (!eq) continue;
            *eq = 0;
            parse_kv(&tmp, line, eq + 1);
        }
        fclose(f);

        if (strcmp(tmp.id, id_or_name) == 0 || strcmp(tmp.name, id_or_name) == 0) {
            *out = tmp;
            found = 1;
            break;
        }
    }
    closedir(d);
    return found ? MD_OK : MD_ERR_NOTFOUND;
}

int container_list(md_container_t **out, int *count) {
    md_mkdir_p(MD_CONTAINERS_DIR, 0755);
    DIR *d = opendir(MD_CONTAINERS_DIR);
    if (!d) { *out = NULL; *count = 0; return MD_OK; }

    md_container_t *arr = calloc(256, sizeof(md_container_t));
    int n = 0;
    struct dirent *ent;
    while ((ent = readdir(d)) != NULL && n < 256) {
        if (ent->d_name[0] == '.') continue;
        if (container_load(ent->d_name, &arr[n]) == MD_OK) n++;
    }
    closedir(d);
    *out = arr;
    *count = n;
    return MD_OK;
}
