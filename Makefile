# MiniDocker - Makefile
# Builds the CLI runtime (minidocker) and the GTK3 GUI (minidocker-gui)

CC       = gcc
CFLAGS   = -Wall -Wextra -D_GNU_SOURCE -O2 -Iinclude -Igui
LDFLAGS  =

CORE_SRCS = src/common.c src/container.c src/cgroup.c src/mount_ns.c \
            src/network.c src/image.c src/logs.c src/monitor.c

CLI_SRCS  = src/main.c $(CORE_SRCS)
GUI_SRCS  = gui/main_gui.c gui/i18n.c gui/theme.c $(CORE_SRCS)

GTK_CFLAGS := $(shell pkg-config --cflags gtk+-3.0)
GTK_LIBS   := $(shell pkg-config --libs gtk+-3.0)

BIN_DIR = bin

.PHONY: all cli gui clean install deps

all: cli gui

cli: $(BIN_DIR)/minidocker

gui: $(BIN_DIR)/minidocker-gui

$(BIN_DIR):
	mkdir -p $(BIN_DIR)

$(BIN_DIR)/minidocker: $(CLI_SRCS) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(CLI_SRCS) -o $@ $(LDFLAGS)

$(BIN_DIR)/minidocker-gui: $(GUI_SRCS) | $(BIN_DIR)
	$(CC) $(CFLAGS) $(GTK_CFLAGS) $(GUI_SRCS) -o $@ $(GTK_LIBS) $(LDFLAGS)

# Installs required build dependencies on Debian/Ubuntu systems
deps:
	sudo apt-get update
	sudo apt-get install -y build-essential pkg-config libgtk-3-dev \
		iproute2 iptables util-linux tar

install: all
	install -Dm755 $(BIN_DIR)/minidocker /usr/local/bin/minidocker
	install -Dm755 $(BIN_DIR)/minidocker-gui /usr/local/bin/minidocker-gui

clean:
	rm -rf $(BIN_DIR)
