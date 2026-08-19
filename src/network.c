#include "../include/network.h"
#include "../include/common.h"
#include <stdarg.h>

static int run_cmd(const char *fmt, ...) {
    char cmd[1024];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(cmd, sizeof(cmd), fmt, ap);
    va_end(ap);
    md_log_debug("exec: %s", cmd);
    int rc = system(cmd);
    if (rc != 0) md_log_debug("command exited with %d: %s", rc, cmd);
    return rc;
}

int network_bridge_ensure(const char *bridge_name, const char *bridge_ip) {
    char cmd[512];
    snprintf(cmd, sizeof(cmd), "ip link show %s > /dev/null 2>&1", bridge_name);
    if (system(cmd) != 0) {
        run_cmd("ip link add name %s type bridge", bridge_name);
        run_cmd("ip addr add %s dev %s", bridge_ip, bridge_name);
        run_cmd("ip link set %s up", bridge_name);
        run_cmd("sysctl -w net.ipv4.ip_forward=1 > /dev/null 2>&1");
        md_log_info("virtual bridge %s created (%s)", bridge_name, bridge_ip);
    } else {
        md_log_debug("bridge %s already exists", bridge_name);
    }
    return MD_OK;
}

int network_veth_create(const char *id, pid_t container_pid,
                         const char *bridge_name, const char *container_ip,
                         const char *gateway_ip) {
    char veth_host[32], veth_cont[32];
    snprintf(veth_host, sizeof(veth_host), "veth%.8s", id);
    snprintf(veth_cont, sizeof(veth_cont), "ceth%.8s", id);

    run_cmd("ip link add %s type veth peer name %s", veth_host, veth_cont);
    run_cmd("ip link set %s master %s", veth_host, bridge_name);
    run_cmd("ip link set %s up", veth_host);
    run_cmd("ip link set %s netns %d", veth_cont, container_pid);

    run_cmd("nsenter -t %d -n ip link set lo up", container_pid);
    run_cmd("nsenter -t %d -n ip link set %s name eth0", container_pid, veth_cont);
    run_cmd("nsenter -t %d -n ip addr add %s dev eth0", container_pid, container_ip);
    run_cmd("nsenter -t %d -n ip link set eth0 up", container_pid);
    run_cmd("nsenter -t %d -n ip route add default via %s", container_pid, gateway_ip);

    md_log_info("network attached: %s <-> %s (%s via %s)", veth_host, veth_cont,
                container_ip, gateway_ip);
    return MD_OK;
}

int network_veth_destroy(const char *id) {
    char veth_host[32];
    snprintf(veth_host, sizeof(veth_host), "veth%.8s", id);
    run_cmd("ip link delete %s 2>/dev/null", veth_host);
    return MD_OK;
}

int network_dns_setup(const char *rootfs, const char *dns_ip) {
    char path[MD_MAX_PATH];
    snprintf(path, sizeof(path), "%s/etc/resolv.conf", rootfs);
    md_mkdir_p(path, 0755); /* ensure /etc exists via parent creation trick */
    FILE *f = fopen(path, "w");
    if (!f) return MD_ERR_IO;
    fprintf(f, "nameserver %s\n", dns_ip[0] ? dns_ip : "8.8.8.8");
    fclose(f);
    return MD_OK;
}

int network_port_forward(const char *host_ip, int host_port,
                          const char *container_ip, int container_port, int add) {
    if (add) {
        run_cmd("iptables -t nat -A PREROUTING -p tcp -d %s --dport %d "
                "-j DNAT --to-destination %s:%d",
                host_ip, host_port, container_ip, container_port);
        run_cmd("iptables -t nat -A POSTROUTING -j MASQUERADE");
        md_log_info("port forward %s:%d -> %s:%d enabled",
                    host_ip, host_port, container_ip, container_port);
    } else {
        run_cmd("iptables -t nat -D PREROUTING -p tcp -d %s --dport %d "
                "-j DNAT --to-destination %s:%d",
                host_ip, host_port, container_ip, container_port);
    }
    return MD_OK;
}

int network_list_allocated_ip(char *out_ip, size_t len) {
    static int counter = 2;
    snprintf(out_ip, len, "172.30.0.%d/24", counter++);
    if (counter > 250) counter = 2;
    return MD_OK;
}
