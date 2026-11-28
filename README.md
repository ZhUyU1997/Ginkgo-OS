<div align="center">

<img src="docs/Ginkgo.svg" alt="Ginkgo OS 银杏操作系统 logo" width="140">

<h1>Ginkgo OS · 银杏操作系统</h1>

<p>
  <b>从零实现的 RISC-V 64 位类 Unix 操作系统</b><br>
  A hobby RISC-V 64 Unix-like operating system with kernel, VFS, IPC and GUI.
</p>

[![License: MIT](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)
![RISC-V 64](https://img.shields.io/badge/Arch-RISC--V%2064-blueviolet)
![QEMU](https://img.shields.io/badge/Emulator-QEMU%206.x-orange)
![C11](https://img.shields.io/badge/Language-C11-555)
![PRs Welcome](https://img.shields.io/badge/PRs-welcome-brightgreen)

<p>
  <a href="#项目简介">项目简介</a> ·
  <a href="#运行截图">运行截图</a> ·
  <a href="#快速开始">快速开始</a> ·
  <a href="#系统架构">系统架构</a> ·
  <a href="#内核设计">内核设计</a> ·
  <a href="#路线图">路线图</a> ·
  <a href="#常见问题">FAQ</a>
</p>

</div>

---

## 项目简介

Ginkgo OS（银杏操作系统）是一个从零实现的 **RISC-V 64 位（RV64G / LP64D）操作系统**，运行在 **QEMU virt** 虚拟机上。项目包含自研内核、Sv39 虚拟内存、基于定时器的抢占式调度、VMO 与 IPC、cpio 根文件系统与 VFS、virtio 设备驱动，以及用户态窗口管理器（WM）和图形桌面。

它适合用来学习 **操作系统内核、RISC-V 特权级切换、虚拟内存、设备驱动、进程间通信、文件系统与图形栈** 的实现。项目使用 C11 编写，采用 Kbuild 风格的 Makefile 构建，可在 Ubuntu / Debian 上编译并在 QEMU 中直接运行。

**English:** Ginkgo OS is a hobby RISC-V 64 Unix-like operating system that runs on QEMU. It features a custom kernel, Sv39 virtual memory, VMO/IPC, a cpio/VFS stack, virtio drivers, a user-space window manager and a graphical desktop.

**适合谁：** 操作系统课程学习者、RISC-V / QEMU 爱好者、OSDev 初学者，以及想研究用户态图形栈、IPC 和文件系统服务的开发者。

> **关键词：** RISC-V、RV64、QEMU、操作系统、OS 内核、hobby OS、QEMU virt、Sv39、虚拟内存、IPC、VMO、VFS、cpio、virtio、窗口管理器、GUI、C 语言。

---

## 运行截图

<p align="center">
  <img src="docs/screenshots/apps.png" alt="Ginkgo OS 1280×800 合并展示：eyes、扫雷、PlutoSVG、Dock" width="720">
</p>

<p align="center">
  <img src="docs/screenshots/demo.gif" alt="Ginkgo OS 桌面、Dock、窗口最大化/还原/关闭演示" width="380">
</p>

> 大屏合并展示为临时 **1280×800** 分辨率（源码默认 640×480）；交互动图来自实际运行画面（480×360），均使用 QEMU 6.2 + virtio-gpu。

---

## 特性

- **RISC-V 64 位内核**：M 态引导、S 态内核、Sv39 三级页表、trap/中断委托、PLIC 与 CLINT。
- **抢占式调度**：20 ms 定时器触发 `NEED_RESCHED`，FIFO ready 队列；CFS 调度器规划中。
- **对象模型**：`class()` 宏 + 链接器段（`.class.type` / `.class.table`）自动注册，支持父子类与 `dynamic_cast` 风格转换。
- **设备树配置**：`arch/riscv64-virt.xjil` 描述 virtio-mmio 设备，构建时嵌入 `.dtree` 段。
- **VMO 与 IPC**：VMO 共享内存、slot 能力句柄、`ipc_call` / `ipc_return`，以及 futex、信号量、互斥锁。
- **45 个系统调用**：进程/线程、VMO、IPC、时间、事件、FIFO、framebuffer 等。
- **VFS + cpio**：virtio-blk 上的 cpio 根文件系统，用户态 `vfs_server` 提供文件服务。
- **图形栈**：virtio-gpu framebuffer、用户态 `wm`、gato surface/render；圆角窗口 + 交通灯标题栏、最大化/关闭、Dock 图标与半透明底板。
- **现代前端能力**：FlexLayout 布局、PlutoVG / PlutoSVG 矢量渲染、TrueType 中文字体、QuickJS 脚本示例。
- **可测试**：`ut/` 内核单元测试，`make UT=1 qemu` 编译运行。

---

## 快速开始

### 环境要求

| 依赖 | 版本 / 说明 |
| --- | --- |
| Linux | Ubuntu 22.04 测试通过；Debian 等发行版需安装对应软件包 |
| RISC-V 工具链 | `riscv64-unknown-elf-gcc` 10.2+ |
| QEMU | `qemu-system-riscv64` 6.x（仓库已包含 QEMU ≥ 6.0 所需的 PMP 初始化） |
| 其他 | `make`、`cpio`、`git` |

### 安装依赖（Ubuntu / Debian）

```bash
sudo apt update
sudo apt install -y build-essential gcc-riscv64-unknown-elf qemu-system-misc cpio git
```

### 编译与运行

```bash
git clone git@github.com:ZhUyU1997/Ginkgo-OS.git
cd Ginkgo-OS

make -j$(nproc)     # 编译内核与用户态程序
make qemu           # 生成 fs.img 并启动 QEMU
```

启动后会打开 QEMU 图形窗口并进入 Ginkgo OS 桌面；串口日志输出到当前终端。在 `-serial stdio` 模式下，先按 `Ctrl-a` 再按 `x` 可退出 QEMU。

> **无图形环境提示：** 可将 `make qemu` 中的 `-serial stdio` 改为 `-serial file:serial.log`，配合 `-display none` 运行；也可以使用 QEMU 内置 VNC 后端：`-display vnc=127.0.0.1:1`，然后用 VNC 客户端连接 `127.0.0.1:5901` 查看桌面。

### 运行单元测试

```bash
make UT=1 qemu
```

---

## 系统架构

```mermaid
flowchart TB
    subgraph M["M-mode (arch/head.S, arch/start.c)"]
        A["_entry"] --> B["start(): clear BSS<br/>delegate traps<br/>CLINT timer<br/>PMP"]
    end

    B -->|mret| C["main() (init/main.c)"]

    subgraph K["S-mode kernel"]
        C --> D["MM: buddy / kalloc / Sv39"]
        C --> E["class / device / XJIL"]
        C --> F["sched / thread / process"]
        C --> G["VMO / IPC / futex"]
        C --> H["VFS / cpio"]
        C --> I["virtio: blk / gpu / input"]
    end

    C --> J["/bin/vfs_server"]
    C --> K2["/bin/wm"]
    C --> L["/bin/dock"]
    J --> N["用户应用: eyes / game / flex / pluto / qjs ..."]
    K2 --> N
```

### 启动链路

```text
_entry (M)
  └─ start(): clear_bss → medeleg/mideleg → CLINT timer → PMP → mret
       └─ main()
            ├─ do_trap_init() / do_mem_init() / do_class_init()
            ├─ do_futex_init() / do_kvm_init() / do_task_init()
            ├─ do_device_init() / do_vfs_init()
            └─ do_sched_init()
                 └─ do_user_init()
                      ├─ virtio-blk → cpio 挂载到 "/"
                      ├─ launch /bin/vfs_server
                      ├─ launch /bin/wm
                      └─ launch /bin/dock
```

### 目录结构

| 路径 | 说明 |
| --- | --- |
| `arch/` | 启动、异常/trap、Sv39 分页、syscall 表生成、XJIL 设备树 |
| `core/` | 对象模型、设备、调度、线程/进程、VMO、IPC、futex、图形 surface |
| `mm/` | buddy 分配器、kalloc、内存池 |
| `driver/` | UART、PLIC、CLINT、virtio block/gpu/keyboard/tablet/net |
| `fs/` | cpio 文件系统与 VFS |
| `user/` | 用户 libc/libx/gato、WM 客户端、服务与桌面应用 |
| `rootfs/` | 打包为 cpio 的根文件系统（字体、SVG、JS） |
| `ut/` | 内核单元测试 |
| `scripts/` | Kbuild 风格构建脚本 |

### QEMU 设备

| virtio-mmio bus | 设备 | 用途 |
| --- | --- | --- |
| 0 | `virtio-blk` | cpio 根文件系统 |
| 1 | `virtio-gpu` | 640×480 framebuffer |
| 2 | `virtio-net` | 网络设备框架（开发中） |
| 3 | `virtio-tablet` | 绝对坐标鼠标 |
| 4 | `virtio-keyboard` | 键盘输入 |

---

## 内核设计

### 启动与特权级

`arch/head.S` 在 M 态设置栈、屏蔽中断并跳转到 `start()`。`start()` 清空 BSS、配置 `medeleg`/`mideleg` 将异常与中断委托给 S 态、初始化 CLINT 定时器、配置 PMP，然后通过 `mret` 进入 `main()`。

> QEMU ≥ 6.0 要求至少存在一条 PMP 规则才允许 `mret` 返回 S 态；本仓库在 `arch/start.c` 中配置了覆盖全部物理内存的 TOR 区域。

### 对象模型与设备树

内核用 `class(name, parent)` 宏描述类型，借助链接器段自动收集 class 信息与构造器，实现类似面向对象的继承、类型转换和自动初始化。设备通过 `arch/riscv64-virt.xjil` 声明，构建时经 `arch/dtree.S` 的 `.incbin` 嵌入 `.dtree` 段，启动时由 XJIL 解析并 probe。

### 内存管理与 VMO

物理内存由 buddy 分配器管理，页表采用 Sv39 三级结构。VMO（Virtual Memory Object）作为可共享的内存对象，可以通过 slot 句柄映射到进程地址空间，是 WM 共享窗口 surface 和 IPC 传递大块数据的基础。

### 调度与同步

每个 20 ms 定时器中断会为当前线程设置 `NEED_RESCHED`，在 trap 返回路径触发调度。当前实现为 FIFO ready 队列；CFS、线程退出回收等仍在完善。同步原语包括自旋锁、信号量、互斥锁、等待队列与 futex。

### IPC

IPC 由内核对象和用户态客户端库共同实现：客户端通过 `ipc_call` 发送消息，服务端在共享缓冲区中读取请求并通过 `ipc_return` 返回；消息中可携带 slot 能力句柄。`vfs_server` 和 `wm` 都是这一机制的使用者。

### VFS 与文件系统

根文件系统是只读 cpio 镜像，通过 virtio-blk 读取。VFS 提供挂载点、路径解析和文件描述符抽象；用户态 `vfs_server` 通过 IPC 提供具体文件操作服务。

### 图形栈

framebuffer 驱动基于 virtio-gpu，初始化 2D resource、attach backing、set scanout，并通过 transfer/flush 更新画面。用户态 `wm` 负责窗口树、事件分发和合成，`gato` 提供 surface 与绘图原语，Dock、eyes、扫雷、FlexLayout 和 PlutoSVG 示例都运行在这一层之上。

### 窗口管理

`wm` 为普通窗口绘制 10px 圆角与 1px 描边，内容裁剪到圆角内；标题栏左侧是红/绿交通灯（关闭/最大化），标题居中，拖动窗口只能从标题栏开始。关闭通过 `WM_CLOSE_EVENT` 通知客户端，客户端清理后调用 `wm_window_destory()` 确认；未确认时 WM 在 `WM_CLOSE_TIMEOUT_MS`（1s）后回收窗口。最大化由 WM 侧按比例缩放内容，并把鼠标坐标反向映射回应用坐标。Dock 使用无边框窗口，图标为无文字的矢量图形，item 使用半透明圆角底板。

---

## 代码规模

以下为粗略统计（含空行与注释）：

| 部分 | 规模 |
| --- | --- |
| 自研内核与用户态代码（不含第三方库） | 约 3.4 万行 C/H/S |
| 全仓库（含 QuickJS、PlutoVG、PlutoSVG、FlexLayout、mimalloc 等） | 约 14.7 万行 C/H/S |
| 内核 ELF | 约 1.26 MiB |
| cpio 根文件系统 | 约 6.04 MiB |

---

## 路线图

- [x] 定时器中断与时钟事件
- [x] framebuffer 与 virtio-gpu
- [x] cpio + VFS + 用户态 `vfs_server`
- [x] 用户态窗口管理器与 Dock
- [x] 圆角窗口/描边、交通灯标题栏、最大化关闭与 Dock 图标
- [ ] CFS 调度器
- [ ] 线程退出与资源回收完善
- [ ] 更完整的 POSIX 系统调用（`open` / `read` / `write` / `exec` / `waitpid` / `pipe` / `signal` / `socket` 等）
- [ ] VFS 性能优化、IO 多路复用、相对路径
- [ ] 动态链接、ELF loader、pthread
- [ ] 更多开发板与真实硬件支持
- [ ] 文档、示例与测试覆盖率提升

---

## 常见问题

**Q: Ginkgo OS 能跑在真实硬件上吗？**<br>
A: 目前主要面向 QEMU `virt` 机器，依赖 virtio-mmio 和固定内存布局。移植到真实开发板需要适配启动固件、设备树与驱动。

**Q: 为什么 QEMU 启动停在 `Hello RISC-V!`？**<br>
A: 旧版本代码在 QEMU ≥ 6.0 上会因未配置 PMP 导致 `mret` 触发非法指令。本仓库已在 `arch/start.c` 中初始化 PMP；如果使用旧提交，请补充 PMP 配置或改用 QEMU 5.2。

**Q: 和 xv6 有什么关系？**<br>
A: 启动、分页和 trap 部分能看到 xv6 风格的影子；Ginkgo OS 在此基础上增加了对象模型、设备树、VMO/IPC、用户态 VFS/WM 和图形桌面。

**Q: 支持中文吗？**<br>
A: 支持。用户态使用 `Droid-Sans-Fallback.ttf` 渲染中文，FlexLayout 示例会显示“银杏操作系统”。

**Q: 应用退出时打印 `ipc_msg: out of range` 是什么原因？**<br>
A: 用户态 IPC 共享缓冲区固定为 16 KiB，部分大窗口或退出路径会超过限制；窗口内容通常仍能正常渲染。该问题已在路线图中。

---

## 参与贡献

欢迎提交 Issue 和 Pull Request：

1. Fork 本仓库并创建功能分支。
2. 保持现有 C11 代码风格，尽量沿用 `class()`、`xjil`、`usys_*` 等抽象。
3. 修改内核核心路径时，尽量在 `ut/` 中补充单元测试。
4. 提交前运行 `make -j$(nproc)` 与 `make UT=1 qemu`，确认编译和启动正常。

如果这个项目对你有帮助，欢迎点一个 Star ⭐

---

## 许可证

本项目使用 [MIT License](LICENSE) 开源。

Copyright (c) 2020-2021 Yu Zhu &lt;891085309@qq.com&gt;

---

## 致谢

Ginkgo OS 参考并使用了以下优秀开源项目：

- [xv6-riscv](https://github.com/mit-pdos/xv6-riscv) — RISC-V 教学操作系统，启动与分页设计的灵感来源
- [QuickJS](https://bellard.org/quickjs/) — 轻量级 JavaScript 引擎
- [PlutoVG](https://github.com/sammycage/plutovg) / [PlutoSVG](https://github.com/sammycage/plutosvg) — 矢量图形与 SVG 渲染
- [FlexLayout](https://github.com/layoutBox/FlexLayout) — Flexbox 布局引擎
- [cJSON](https://github.com/DaveGamble/cJSON) — JSON 解析
- [mimalloc](https://github.com/microsoft/mimalloc) — 内存分配器
- Droid Sans Fallback、ASCII.TTF 等字体资源

---

## 社区

- QQ 群：**943955938**
- 欢迎通过 Issue 反馈问题、提出需求或分享你的修改。

---

**相关主题：** RISC-V · RV64 · QEMU · OSDev · Operating System · Kernel · GUI · Window Manager · VFS · IPC · C11 · Hobby OS
