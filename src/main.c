#define _GNU_SOURCE
#include "../include/common.h"
#include "../include/container.h"
#include "../include/image.h"
#include "../include/logs.h"
#include "../include/monitor.h"
#include <getopt.h>

static void print_usage(void) {
    printf("MiniDocker %s - Lightweight Container Runtime\n\n", MD_VERSION);
    printf("Usage: minidocker <command> [options]\n\n");
    printf("Container commands:\n");
    printf("  run       --name NAME --image IMAGE --cmd CMD [--mem MB] [--cpu CORES]\n");
    printf("            [--disk MB] [--net] [--mount HOST:CONT:MODE] [--restart POLICY]\n");
    printf("  start     <name|id>\n");
    printf("  stop      <name|id>\n");
    printf("  restart   <name|id>\n");
    printf("  pause     <name|id>\n");
    printf("  resume    <name|id>\n");
    printf("  rm        <name|id>\n");
    printf("  exec      <name|id> -- <command>\n");
    printf("  ps        (list containers)\n");
    printf("  logs      <name|id> [-n N] [-f]\n");
    printf("  stats     (live monitor)\n\n");
    printf("Image commands:\n");
    printf("  build     --file Dockerfile --name NAME --tag TAG\n");
    printf("  import    --tar FILE --name NAME --tag TAG\n");
    printf("  export    --name NAME --tag TAG --out FILE\n");
    printf("  rmi       --name NAME --tag TAG\n\n");
    printf("Run 'minidocker gui' to launch the graphical interface.\n");
}

static void print_ps(void) {
    md_container_t *list;
    int n;
    container_list(&list, &n);
    printf("%-14s %-16s %-14s %-10s %6s\n", "ID", "NAME", "IMAGE", "STATE", "PID");
    for (int i = 0; i < n; i++) {
        printf("%-14.14s %-16.16s %-14.14s %-10s %6d\n",
               list[i].id, list[i].name, list[i].image,
               md_state_str(list[i].state), list[i].pid);
    }
    free(list);
}

int main(int argc, char **argv) {
    md_mkdir_p(MD_ROOT, 0755);
    md_mkdir_p(MD_CONTAINERS_DIR, 0755);
    md_mkdir_p(MD_IMAGES_DIR, 0755);
    md_mkdir_p(MD_LOGS_DIR, 0755);

    if (argc < 2) { print_usage(); return 1; }
    const char *command = argv[1];

    if (strcmp(command, "run") == 0) {
        md_container_t c;
        memset(&c, 0, sizeof(c));
        static struct option opts[] = {
            {"name", required_argument, 0, 'n'},
            {"image", required_argument, 0, 'i'},
            {"cmd", required_argument, 0, 'c'},
            {"mem", required_argument, 0, 'm'},
            {"cpu", required_argument, 0, 'p'},
            {"disk", required_argument, 0, 'd'},
            {"net", no_argument, 0, 'N'},
            {"mount", required_argument, 0, 'M'},
            {"restart", required_argument, 0, 'r'},
            {0,0,0,0}
        };
        int idx, opt;
        optind = 2;
        while ((opt = getopt_long(argc, argv, "n:i:c:m:p:d:NM:r:", opts, &idx)) != -1) {
            switch (opt) {
                case 'n': snprintf(c.name, sizeof(c.name), "%s", optarg); break;
                case 'i': snprintf(c.image, sizeof(c.image), "%s", optarg); break;
                case 'c': snprintf(c.command, sizeof(c.command), "%s", optarg); break;
                case 'm': c.mem_limit_mb = atol(optarg); break;
                case 'p': c.cpu_limit_cores = atof(optarg); break;
                case 'd': c.disk_limit_mb = atol(optarg); break;
                case 'N': c.net_enabled = 1; break;
                case 'M': snprintf(c.mounts, sizeof(c.mounts), "%s", optarg); break;
                case 'r':
                    if (strcmp(optarg, "always") == 0) c.restart_policy = 2;
                    else if (strcmp(optarg, "on-failure") == 0) c.restart_policy = 1;
                    else c.restart_policy = 0;
                    break;
            }
        }
        if (strlen(c.name) == 0 || strlen(c.image) == 0) {
            md_log_error("--name and --image are required");
            return 1;
        }
        if (strlen(c.command) == 0) snprintf(c.command, sizeof(c.command), "/bin/sh");

        if (container_create(&c) != MD_OK) return 1;
        if (container_start(&c) != MD_OK) return 1;
        printf("Container started: %s (%s)\n", c.name, c.id);
        return 0;
    }

    if (strcmp(command, "start") == 0 || strcmp(command, "stop") == 0 ||
        strcmp(command, "restart") == 0 || strcmp(command, "pause") == 0 ||
        strcmp(command, "resume") == 0 || strcmp(command, "rm") == 0) {
        if (argc < 3) { md_log_error("container name/id required"); return 1; }
        md_container_t c;
        if (container_load(argv[2], &c) != MD_OK) {
            md_log_error("container not found: %s", argv[2]);
            return 1;
        }
        int rc = MD_OK;
        if (strcmp(command, "start") == 0) rc = container_start(&c);
        else if (strcmp(command, "stop") == 0) rc = container_stop(&c, 10);
        else if (strcmp(command, "restart") == 0) rc = container_restart(&c);
        else if (strcmp(command, "pause") == 0) rc = container_pause(&c);
        else if (strcmp(command, "resume") == 0) rc = container_resume(&c);
        else if (strcmp(command, "rm") == 0) rc = container_remove(&c);
        return rc == MD_OK ? 0 : 1;
    }

    if (strcmp(command, "exec") == 0) {
        if (argc < 4) { md_log_error("usage: exec <name> -- <command>"); return 1; }
        md_container_t c;
        if (container_load(argv[2], &c) != MD_OK) return 1;
        char full_cmd[MD_MAX_LINE] = {0};
        for (int i = 4; i < argc; i++) {
            strncat(full_cmd, argv[i], sizeof(full_cmd) - strlen(full_cmd) - 2);
            strncat(full_cmd, " ", sizeof(full_cmd) - strlen(full_cmd) - 1);
        }
        return container_exec(&c, full_cmd) == 0 ? 0 : 1;
    }

    if (strcmp(command, "ps") == 0) { print_ps(); return 0; }

    if (strcmp(command, "logs") == 0) {
        if (argc < 3) { md_log_error("container name/id required"); return 1; }
        int n = 50, follow = 0;
        for (int i = 3; i < argc; i++) {
            if (strcmp(argv[i], "-f") == 0) follow = 1;
            else if (strcmp(argv[i], "-n") == 0 && i + 1 < argc) n = atoi(argv[++i]);
        }
        return logs_tail(argv[2], n, follow);
    }

    if (strcmp(command, "stats") == 0) {
        return monitor_watch_loop(2, 0);
    }

    if (strcmp(command, "build") == 0) {
        char file[MD_MAX_PATH] = "Dockerfile", name[MD_MAX_NAME] = "", tag[64] = "latest";
        static struct option opts[] = {
            {"file", required_argument, 0, 'f'},
            {"name", required_argument, 0, 'n'},
            {"tag", required_argument, 0, 't'},
            {0,0,0,0}
        };
        int idx, opt;
        optind = 2;
        while ((opt = getopt_long(argc, argv, "f:n:t:", opts, &idx)) != -1) {
            if (opt == 'f') snprintf(file, sizeof(file), "%s", optarg);
            else if (opt == 'n') snprintf(name, sizeof(name), "%s", optarg);
            else if (opt == 't') snprintf(tag, sizeof(tag), "%s", optarg);
        }
        if (strlen(name) == 0) { md_log_error("--name is required"); return 1; }
        return image_build_from_dockerfile(file, name, tag) == MD_OK ? 0 : 1;
    }

    if (strcmp(command, "gui") == 0) {
        md_log_info("Launch the graphical interface with: ./minidocker-gui");
        return 0;
    }

    print_usage();
    return 0;
}
