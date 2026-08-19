#ifndef MD_NETWORK_H
#define MD_NETWORK_H

#include "common.h"
#include <sys/types.h>

int network_bridge_ensure(const char *bridge_name, const char *bridge_ip);
int network_veth_create(const char *id, pid_t container_pid,
                         const char *bridge_name, const char *container_ip,
                         const char *gateway_ip);
int network_veth_destroy(const char *id);
int network_dns_setup(const char *rootfs, const char *dns_ip);
int network_port_forward(const char *host_ip, int host_port,
                          const char *container_ip, int container_port, int add);
int network_list_allocated_ip(char *out_ip, size_t len);

#endif
