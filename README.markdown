# MiniDocker — Lightweight Container Runtime Engine

A compact, educational container runtime written in C, featuring real Linux
namespace isolation, cgroup v2 resource limits, an overlay-mounted root
filesystem, a virtual bridge network, an image builder, and a full GTK3
graphical interface with 5 themes and 3 languages (English, Persian, Chinese).

---

<div dir="ltr">

## 🇬🇧 English

### Overview

MiniDocker is a small container engine implemented from scratch in C. It
creates isolated processes using Linux namespaces (PID, mount, UTS, IPC,
network), enforces resource limits through cgroup v2, builds container
filesystems from a simple Dockerfile-like syntax, and gives you both a
command-line tool and a full desktop GUI to manage everything.

### Features

- **Process isolation** — every container runs in its own PID, mount, UTS,
  and IPC namespace via `clone()`.
- **Namespaces** — `CLONE_NEWPID`, `CLONE_NEWNS`, `CLONE_NEWUTS`,
  `CLONE_NEWIPC`, and optional `CLONE_NEWNET`.
- **RAM limits** — enforced with `memory.max` under cgroup v2.
- **CPU limits** — enforced with `cpu.max` (quota/period) under cgroup v2.
- **Disk limits** — soft-enforced quota tracked per container, monitored
  continuously.
- **Mounts** — bind-mount arbitrary host paths into the container as
  read-only or read-write.
- **Virtual network** — automatic Linux bridge + veth pair per container,
  with DNS and optional port forwarding via `iptables`.
- **Image builder** — a minimal `Dockerfile`-style parser supporting
  `FROM`, `RUN`, `COPY`, `ENV`, and `CMD`.
- **CLI** — a full `minidocker` command-line tool (`run`, `start`, `stop`,
  `restart`, `pause`, `resume`, `rm`, `exec`, `ps`, `logs`, `stats`, `build`).
- **Container logs** — persistent, timestamped stdout/stderr logs per
  container, with `tail -f`-style following.
- **Restart policies** — `no`, `on-failure`, and `always`.
- **Live monitor** — CPU%, memory, disk, uptime, and PID tracking, both in
  the CLI (`minidocker stats`) and the GUI's Monitor tab.

### Additional features included beyond the original request

- **Health checks** for running containers.
- **Pause / resume** support via `SIGSTOP` / `SIGCONT`.
- **Image import/export** to and from `tar` archives.
- **Persistent container metadata** stored under `/var/lib/minidocker`.
- **Configurable restart counters** to track flapping containers.
- **A themeable, fully localized GUI** (see below) with a user-configurable
  "support hours" panel: you can enter your own opening time, closing time,
  and slot duration, and the app calculates the next available time slot
  automatically and keeps it updated.

### Graphical Interface

The GUI is built with GTK3 and includes:

- **Containers tab** — create, start, stop, restart, pause, resume, and
  remove containers from a table view.
- **Images tab** — build new images from a Dockerfile.
- **Monitor tab** — a live-refreshing table of CPU/RAM/uptime per container.
- **Logs tab** — view a container's log output.
- **Settings tab** — switch theme and language, and configure your own
  support hours (open time, close time, and appointment slot length); the
  app computes and displays the next available slot for you.

**Themes:** Light, Dark, Windows 11 Default (Fluent/Mica style), Red, Blue.
**Languages:** English (LTR), Persian/Farsi (RTL), Chinese (LTR). Switching
the language automatically flips the interface direction (right-to-left for
Persian, left-to-right for English and Chinese).

### Requirements

- Linux kernel with cgroup v2, user namespaces, and overlayfs support.
- `gcc`, `make`, `pkg-config`.
- GTK3 development headers (for the GUI only).
- `iproute2`, `iptables`, `util-linux` (for `nsenter`), `tar`.
- Root privileges (or `CAP_SYS_ADMIN`) to create namespaces and cgroups.

### Installation

Install the build dependencies (Debian/Ubuntu example):

```bash
sudo apt-get update
sudo apt-get install -y build-essential pkg-config libgtk-3-dev \
    iproute2 iptables util-linux tar
```

Or simply run:

```bash
make deps
```

Build both the CLI and the GUI:

```bash
make all
```

Build only the CLI:

```bash
make cli
```

Build only the GUI:

```bash
make gui
```

Install system-wide (optional):

```bash
sudo make install
```

Binaries are produced in the `bin/` directory: `bin/minidocker` (CLI) and
`bin/minidocker-gui` (GUI).

### Usage examples

Run a new container:

```bash
sudo bin/minidocker run --name web1 --image alpine --cmd "/bin/sh" \
    --mem 256 --cpu 1.0 --disk 1024 --net --restart on-failure
```

List containers:

```bash
sudo bin/minidocker ps
```

Stop / restart / remove:

```bash
sudo bin/minidocker stop web1
sudo bin/minidocker restart web1
sudo bin/minidocker rm web1
```

View logs:

```bash
sudo bin/minidocker logs web1 -n 100 -f
```

Live resource monitor:

```bash
sudo bin/minidocker stats
```

Build an image from a Dockerfile:

```bash
sudo bin/minidocker build --file examples/Dockerfile --name myapp --tag latest
```

Launch the GUI:

```bash
sudo bin/minidocker-gui
```

### Project layout

```
minidocker/
├── include/         Public headers for the core engine
├── src/              Core engine implementation (namespaces, cgroups,
│                       mounts, network, images, logs, monitor, CLI)
├── gui/               GTK3 GUI, theme engine, and translations
├── examples/          Sample Dockerfile
├── Makefile
└── README.md
```

### Notes on safety and scope

This project is intended for learning and experimentation with Linux
container primitives. It is not a production-grade replacement for Docker,
containerd, or runc — it does not implement seccomp filtering, user ID
remapping, image layer de-duplication, or a full OCI-compatible image
format. Contributions and forks that extend these areas are welcome.

</div>

---

<div dir="rtl" align="right">

## 🇮🇷 فارسی

### معرفی

MiniDocker یک موتور کانتینر کوچک است که به‌طور کامل با زبان C پیاده‌سازی
شده است. این پروژه پردازه‌ها را با استفاده از Namespace های لینوکس (PID،
mount، UTS، IPC، شبکه) ایزوله می‌کند، محدودیت منابع را از طریق cgroup
نسخه ۲ اعمال می‌کند، فایل‌سیستم کانتینر را با یک سینتکس ساده شبیه
Dockerfile می‌سازد و هم یک ابزار خط فرمان و هم یک رابط گرافیکی کامل برای
مدیریت همه‌چیز در اختیار شما قرار می‌دهد.

### ویژگی‌ها

- **ایزوله‌سازی پردازه (Process Isolation)** — هر کانتینر در Namespace های
  مستقل PID، mount، UTS و IPC از طریق فراخوانی `clone()` اجرا می‌شود.
- **Namespace** — پشتیبانی از `CLONE_NEWPID`، `CLONE_NEWNS`،
  `CLONE_NEWUTS`، `CLONE_NEWIPC` و به‌صورت اختیاری `CLONE_NEWNET`.
- **محدودیت RAM** — از طریق `memory.max` در cgroup نسخه ۲ اعمال می‌شود.
- **محدودیت CPU** — از طریق `cpu.max` (quota/period) در cgroup نسخه ۲
  اعمال می‌شود.
- **محدودیت Disk** — سهمیه دیسک به‌صورت نرم اعمال و به‌طور مداوم پایش
  می‌شود.
- **Mount** — امکان بایند کردن هر مسیر دلخواه از میزبان به داخل کانتینر،
  با حالت فقط‌خواندنی یا خواندنی-نوشتنی.
- **شبکه مجازی (Virtual Network)** — ایجاد خودکار یک بریج لینوکسی و جفت
  veth برای هر کانتینر، همراه با تنظیم DNS و امکان port forwarding از
  طریق `iptables`.
- **سازنده ایمیج (Image Builder)** — یک تفسیرگر ساده شبیه Dockerfile با
  پشتیبانی از دستورات `FROM`، `RUN`، `COPY`، `ENV` و `CMD`.
- **رابط خط فرمان (CLI)** — ابزار کامل `minidocker` با دستورات `run`،
  `start`، `stop`، `restart`، `pause`، `resume`، `rm`، `exec`، `ps`،
  `logs`، `stats` و `build`.
- **لاگ کانتینرها (Container Logs)** — ثبت دائمی و زمان‌دار خروجی
  stdout/stderr هر کانتینر، با قابلیت دنبال‌کردن مشابه `tail -f`.
- **سیاست راه‌اندازی مجدد (Restart Policy)** — سه حالت `no`،
  `on-failure` و `always`.
- **مانیتور زنده (Monitor)** — پایش درصد CPU، حافظه، دیسک، مدت اجرا و
  شناسه پردازه، هم در CLI (با دستور `minidocker stats`) و هم در تب
  Monitor رابط گرافیکی.

### ویژگی‌های اضافه‌شده فراتر از درخواست اولیه

- **بررسی سلامت (Health Check)** برای کانتینرهای در حال اجرا.
- پشتیبانی از **توقف موقت و ادامه (Pause / Resume)** با استفاده از
  سیگنال‌های `SIGSTOP` و `SIGCONT`.
- **درون‌ریزی و برون‌ریزی ایمیج** به/از فایل‌های `tar`.
- **ذخیره‌سازی دائمی اطلاعات کانتینر** در مسیر `/var/lib/minidocker`.
- **شمارنده راه‌اندازی مجدد** برای پیگیری کانتینرهایی که به‌طور مکرر
  خراب می‌شوند.
- **رابط گرافیکی کاملاً چندزبانه و قابل تم‌بندی** (در ادامه توضیح داده
  شده) به همراه بخش «ساعات پشتیبانی» که کاملاً توسط کاربر قابل تنظیم
  است: می‌توانید زمان شروع، زمان پایان و مدت هر نوبت را وارد کنید و
  برنامه به‌طور خودکار نوبت بعدی را محاسبه کرده و به‌روز نگه می‌دارد.

### رابط گرافیکی

رابط گرافیکی با GTK3 ساخته شده و شامل موارد زیر است:

- **تب کانتینرها** — ساخت، شروع، توقف، راه‌اندازی مجدد، توقف موقت، ادامه
  و حذف کانتینرها از یک جدول.
- **تب ایمیج‌ها** — ساخت ایمیج جدید از روی یک Dockerfile.
- **تب مانیتور** — جدولی زنده از میزان CPU، RAM و مدت اجرای هر کانتینر.
- **تب لاگ‌ها** — مشاهده خروجی لاگ هر کانتینر.
- **تب تنظیمات** — تغییر پوسته و زبان، و همچنین تنظیم ساعات پشتیبانی
  دلخواه خودتان (زمان شروع، زمان پایان و مدت هر نوبت)؛ برنامه نوبت بعدی
  را برایتان محاسبه و نمایش می‌دهد.

**پوسته‌ها:** روشن، تیره، پیش‌فرض ویندوز ۱۱ (سبک Fluent/Mica)، قرمز، آبی.
**زبان‌ها:** انگلیسی (چپ‌چین)، فارسی (راست‌چین)، چینی (چپ‌چین). با تغییر
زبان، جهت کل رابط کاربری نیز به‌طور خودکار تغییر می‌کند (راست‌به‌چپ برای
فارسی، چپ‌به‌راست برای انگلیسی و چینی).

### پیش‌نیازها

- هسته لینوکس با پشتیبانی از cgroup نسخه ۲، user namespace و overlayfs.
- `gcc`، `make`، `pkg-config`.
- هدرهای توسعه GTK3 (فقط برای رابط گرافیکی).
- `iproute2`، `iptables`، `util-linux` (برای `nsenter`)، `tar`.
- دسترسی root (یا `CAP_SYS_ADMIN`) برای ساخت namespace و cgroup.

### مراحل نصب

نصب پیش‌نیازهای ساخت (نمونه برای Debian/Ubuntu):

```bash
sudo apt-get update
sudo apt-get install -y build-essential pkg-config libgtk-3-dev \
    iproute2 iptables util-linux tar
```

یا به‌سادگی دستور زیر را اجرا کنید:

```bash
make deps
```

ساخت همزمان CLI و رابط گرافیکی:

```bash
make all
```

ساخت فقط نسخه CLI:

```bash
make cli
```

ساخت فقط رابط گرافیکی:

```bash
make gui
```

نصب سراسری روی سیستم (اختیاری):

```bash
sudo make install
```

فایل‌های اجرایی در مسیر `bin/` ساخته می‌شوند: `bin/minidocker` (خط فرمان)
و `bin/minidocker-gui` (رابط گرافیکی).

### نمونه‌های استفاده

اجرای یک کانتینر جدید:

```bash
sudo bin/minidocker run --name web1 --image alpine --cmd "/bin/sh" \
    --mem 256 --cpu 1.0 --disk 1024 --net --restart on-failure
```

نمایش لیست کانتینرها:

```bash
sudo bin/minidocker ps
```

توقف / راه‌اندازی مجدد / حذف:

```bash
sudo bin/minidocker stop web1
sudo bin/minidocker restart web1
sudo bin/minidocker rm web1
```

مشاهده لاگ‌ها:

```bash
sudo bin/minidocker logs web1 -n 100 -f
```

مانیتور زنده منابع:

```bash
sudo bin/minidocker stats
```

ساخت ایمیج از روی Dockerfile:

```bash
sudo bin/minidocker build --file examples/Dockerfile --name myapp --tag latest
```

اجرای رابط گرافیکی:

```bash
sudo bin/minidocker-gui
```

### نکته درباره محدوده و ایمنی پروژه

این پروژه برای یادگیری و آزمایش مفاهیم پایه‌ای کانتینرهای لینوکسی طراحی
شده است و جایگزینی برای ابزارهای صنعتی مانند Docker، containerd یا runc
در محیط تولید نیست؛ فیلتر seccomp، نگاشت شناسه کاربری (user ID
remapping)، حذف تکرار لایه‌های ایمیج و فرمت کامل سازگار با OCI در آن
پیاده‌سازی نشده‌اند. مشارکت و توسعه در این زمینه‌ها با آغوش باز پذیرفته
می‌شود.

</div>

---

<div dir="ltr">

## 🇨🇳 中文（简体）

### 项目简介

MiniDocker 是一个完全使用 C 语言从零实现的轻量级容器运行时引擎。它通过
Linux 命名空间（PID、mount、UTS、IPC、网络）实现进程隔离，通过 cgroup v2
实施资源限制，使用类似 Dockerfile 的简易语法构建容器文件系统，并同时提供
命令行工具和完整的桌面图形界面来管理这一切。

### 功能特性

- **进程隔离（Process Isolation）** — 每个容器通过 `clone()` 运行在独立
  的 PID、mount、UTS 和 IPC 命名空间中。
- **命名空间（Namespace）** — 支持 `CLONE_NEWPID`、`CLONE_NEWNS`、
  `CLONE_NEWUTS`、`CLONE_NEWIPC`，以及可选的 `CLONE_NEWNET`。
- **内存限制（RAM）** — 通过 cgroup v2 的 `memory.max` 强制执行。
- **CPU 限制** — 通过 cgroup v2 的 `cpu.max`（quota/period）强制执行。
- **磁盘限制（Disk）** — 按容器进行软配额跟踪，并持续监控。
- **挂载（Mount）** — 可将主机上的任意路径以只读或读写方式绑定挂载到容器
  内部。
- **虚拟网络（Virtual Network）** — 为每个容器自动创建 Linux 网桥和 veth
  设备对，并配置 DNS，可选通过 `iptables` 实现端口转发。
- **镜像构建器（Image Builder）** — 一个简易的类 Dockerfile 解析器，支持
  `FROM`、`RUN`、`COPY`、`ENV` 和 `CMD` 指令。
- **命令行界面（CLI）** — 功能完整的 `minidocker` 命令行工具，支持
  `run`、`start`、`stop`、`restart`、`pause`、`resume`、`rm`、`exec`、
  `ps`、`logs`、`stats`、`build` 等命令。
- **容器日志（Container Logs）** — 为每个容器持久保存带时间戳的
  stdout/stderr 日志，并支持类似 `tail -f` 的实时跟踪。
- **重启策略（Restart Policy）** — 支持 `no`、`on-failure`、`always` 三种
  策略。
- **实时监控（Monitor）** — 跟踪 CPU 占用率、内存、磁盘、运行时间和进程
  号，命令行（`minidocker stats`）和图形界面的“监控”标签页均可查看。

### 超出原始需求的附加功能

- 为运行中的容器提供**健康检查（Health Check）**。
- 通过 `SIGSTOP` / `SIGCONT` 支持**暂停 / 恢复（Pause / Resume）**。
- 支持将镜像**导入/导出**为 `tar` 归档文件。
- 容器元数据**持久化保存**在 `/var/lib/minidocker` 目录下。
- **重启次数计数器**，用于跟踪频繁崩溃重启的容器。
- **可换主题、完全本地化的图形界面**（见下文），并附带一个完全由用户
  自定义的“服务时间”面板：您可以输入自己的开始时间、结束时间以及每个
  时段的时长，应用会自动计算并实时更新下一个可用时段。

### 图形界面

图形界面基于 GTK3 构建，包含以下部分：

- **容器标签页** — 在表格视图中创建、启动、停止、重启、暂停、恢复和删除
  容器。
- **镜像标签页** — 根据 Dockerfile 构建新镜像。
- **监控标签页** — 实时刷新显示每个容器的 CPU/内存/运行时间表格。
- **日志标签页** — 查看容器的日志输出。
- **设置标签页** — 切换主题和语言，并配置您自己的服务时间（开始时间、
  结束时间和预约时段长度）；应用会为您计算并显示下一个可用时段。

**主题：** 浅色、深色、Windows 11 默认（Fluent/Mica 风格）、红色、蓝色。
**语言：** 英语（从左到右）、波斯语（从右到左）、中文（从左到右）。切换
语言时，界面方向会自动翻转（波斯语为从右到左，英语和中文为从左到右）。

### 环境要求

- 支持 cgroup v2、user namespace 和 overlayfs 的 Linux 内核。
- `gcc`、`make`、`pkg-config`。
- GTK3 开发头文件（仅图形界面需要）。
- `iproute2`、`iptables`、`util-linux`（提供 `nsenter`）、`tar`。
- root 权限（或 `CAP_SYS_ADMIN`）以创建命名空间和 cgroup。

### 安装步骤

安装构建依赖（以 Debian/Ubuntu 为例）：

```bash
sudo apt-get update
sudo apt-get install -y build-essential pkg-config libgtk-3-dev \
    iproute2 iptables util-linux tar
```

或者直接运行：

```bash
make deps
```

同时构建命令行工具和图形界面：

```bash
make all
```

仅构建命令行工具：

```bash
make cli
```

仅构建图形界面：

```bash
make gui
```

安装到系统（可选）：

```bash
sudo make install
```

生成的可执行文件位于 `bin/` 目录下：`bin/minidocker`（命令行）和
`bin/minidocker-gui`（图形界面）。

### 使用示例

运行一个新容器：

```bash
sudo bin/minidocker run --name web1 --image alpine --cmd "/bin/sh" \
    --mem 256 --cpu 1.0 --disk 1024 --net --restart on-failure
```

列出所有容器：

```bash
sudo bin/minidocker ps
```

停止 / 重启 / 删除：

```bash
sudo bin/minidocker stop web1
sudo bin/minidocker restart web1
sudo bin/minidocker rm web1
```

查看日志：

```bash
sudo bin/minidocker logs web1 -n 100 -f
```

实时资源监控：

```bash
sudo bin/minidocker stats
```

根据 Dockerfile 构建镜像：

```bash
sudo bin/minidocker build --file examples/Dockerfile --name myapp --tag latest
```

启动图形界面：

```bash
sudo bin/minidocker-gui
```

### 项目结构

```
minidocker/
├── include/         核心引擎的公共头文件
├── src/              核心引擎实现（命名空间、cgroup、挂载、网络、
│                       镜像、日志、监控、命令行）
├── gui/               GTK3 图形界面、主题引擎与多语言翻译
├── examples/          示例 Dockerfile
├── Makefile
└── README.md
```

### 关于安全性与适用范围的说明

本项目旨在用于学习和实验 Linux 容器的基础原理，并**不是**可用于生产环境
的 Docker、containerd 或 runc 替代品——它没有实现 seccomp 过滤、用户 ID
重映射、镜像分层去重，也没有实现完整的 OCI 兼容镜像格式。欢迎在这些方向
上进行贡献和扩展。

</div>
