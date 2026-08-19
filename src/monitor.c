#include "../include/monitor.h"
#include "../include/container.h"
#include "../include/cgroup.h"
#include "../include/common.h"
#include <signal.h>
#include <sys/wait.h>

int monitor_snapshot(md_stat_row_t **out, int *count) {
    md_container_t *list = NULL;
    int total = 0;
    container_list(&list, &total);

    md_stat_row_t *rows = calloc(total > 0 ? total : 1, sizeof(md_stat_row_t));
    for (int i = 0; i < total; i++) {
        md_container_t *c = &list[i];
        snprintf(rows[i].id, sizeof(rows[i].id), "%s", c->id);
        snprintf(rows[i].name, sizeof(rows[i].name), "%s", c->name);
        rows[i].state = c->state;
        rows[i].pid = c->pid;
        rows[i].restart_count = c->restart_count;
        rows[i].mem_limit_kb = c->mem_limit_mb * 1024;
        rows[i].disk_limit_mb = c->disk_limit_mb;

        long mem_kb = 0;
        double cpu_pct = 0.0;
        cgroup_read_stats(c->id, &mem_kb, &cpu_pct);
        rows[i].mem_used_kb = mem_kb;
        rows[i].cpu_pct = cpu_pct;

        if (c->state == MD_STATE_RUNNING && c->started_at > 0)
            rows[i].uptime_sec = (md_now_ms() - c->started_at) / 1000;
    }

    free(list);
    *out = rows;
    *count = total;
    return MD_OK;
}

int monitor_free_rows(md_stat_row_t *rows) {
    free(rows);
    return MD_OK;
}

int monitor_healthcheck(const char *id) {
    md_container_t c;
    if (container_load(id, &c) != MD_OK) return MD_ERR_NOTFOUND;
    if (c.state != MD_STATE_RUNNING) return MD_ERR_GENERIC;
    if (kill(c.pid, 0) != 0) return MD_ERR_GENERIC;
    return MD_OK;
}

int monitor_watch_loop(int interval_sec, int iterations) {
    int i = 0;
    while (iterations <= 0 || i < iterations) {
        md_stat_row_t *rows;
        int count;
        monitor_snapshot(&rows, &count);

        printf("\033[2J\033[H"); /* clear screen */
        printf("MiniDocker Monitor - %d container(s)\n", count);
        printf("%-10s %-16s %-10s %8s %10s %10s %10s\n",
               "ID", "NAME", "STATE", "PID", "CPU%", "MEM(MB)", "UPTIME(s)");
        for (int j = 0; j < count; j++) {
            printf("%-10.10s %-16.16s %-10s %8d %9.1f%% %10.1f %10ld\n",
                   rows[j].id, rows[j].name, md_state_str(rows[j].state),
                   rows[j].pid, rows[j].cpu_pct,
                   rows[j].mem_used_kb / 1024.0, rows[j].uptime_sec);
        }
        monitor_free_rows(rows);

        if (iterations > 0 && ++i >= iterations) break;
        sleep(interval_sec);
    }
    return MD_OK;
}
