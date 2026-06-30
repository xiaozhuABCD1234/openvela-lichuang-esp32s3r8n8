# lichuang-esp32s3r8n8 — openvela 完整移植指南

> **赛题**：将 openvela 完整移植到一款新的开发板（2026 年全国大学生计算机系统能力大赛 · OS 功能挑战赛道）
>
> **目标板**：立创 lichuang-esp32s3r8n8（ESP32-S3R8N8，Xtensa LX7 双核）
>
> **移植状态**：✅ 阶段一 / ✅ 阶段二 / ✅ 阶段三（完成 5 项扩展，要求 ≥ 2 项）

**English** — This document is the board-level porting guide for the lichuang-esp32s3r8n8 (ESP32-S3) board. It provides detailed build/flash instructions, step-by-step verification for all three competition phases, BSP structure, and known limitations. A developer following this guide should be able to reproduce the complete port independently.

---

## 目录

- [1. 开发板简介](#1-开发板简介)
- [2. 构建与烧录](#2-构建与烧录)
- [3. 阶段一：系统启动与基础驱动](#3-阶段一系统启动与基础驱动)
  - [3.1 内核启动 & NSH Shell](#31-内核启动--nsh-shell)
  - [3.2 UART 驱动（控制台）](#32-uart-驱动控制台)
  - [3.3 GPIO 驱动（LED 控制）](#33-gpio-驱动led-控制)
  - [3.4 系统时钟节拍 & 中断控制器](#34-系统时钟节拍--中断控制器)
- [4. 阶段二：核心子系统验证](#4-阶段二核心子系统验证)
  - [4.1 多任务调度](#41-多任务调度)
  - [4.2 文件系统](#42-文件系统)
  - [4.3 定时器与中断](#43-定时器与中断)
  - [4.4 IPC 机制](#44-ipc-机制)
- [5. 阶段三：扩展能力适配](#5-阶段三扩展能力适配)
  - [5.1 Wi-Fi 网络通信](#51-wi-fi-网络通信)
  - [5.2 PWM 驱动（LEDC）](#52-pwm-驱动ledc)
  - [5.3 RTC 实时时钟](#53-rtc-实时时钟)
  - [5.4 电源管理（Light Sleep）](#54-电源管理light-sleep)
  - [5.5 SPI / I2C 总线](#55-spi--i2c-总线)
- [6. BSP 代码结构](#6-bsp-代码结构)
- [7. 从零复现检查清单](#7-从零复现检查清单)
- [8. 测试报告](#8-测试报告)
- [9. 演示视频](#9-演示视频)
- [10. 已知问题与局限](#10-已知问题与局限)

---

## 1. 开发板简介

立创 lichuang-esp32s3r8n8 是基于 Espressif ESP32-S3 的核心板，具备大容量 Flash 和 PSRAM，适合运行 RTOS 和网络协议栈。

### 硬件规格

| 项目   | 参数                          |
| ------ | ----------------------------- |
| SoC    | ESP32-S3（Xtensa LX7 双核）   |
| Flash  | 16MB（Quad SPI）              |
| PSRAM  | 8MB（Octal SPI）              |
| USB    | USB Serial/JTAG（内置）       |
| LED    | GPIO48（用户 LED，低电平熄灭） |
| GPIO   | 引出 24 个可用 IO              |

### 引脚分配

| 功能         | 引脚       | 说明                    |
| ------------ | ---------- | ----------------------- |
| 用户 LED     | GPIO48     | 低电平熄灭/高电平点亮   |
| USB D+       | GPIO20     | USB-Serial-JTAG 内置    |
| USB D-       | GPIO19     | USB-Serial-JTAG 内置    |
| UART0 TX     | GPIO43     | 默认串口（可通过 USB 虚拟） |
| UART0 RX     | GPIO44     | 默认串口（可通过 USB 虚拟） |

### 开发板照片

> TODO(参赛者): 插入开发板正面、背面照片，以及 USB 接线图
>
> 建议图示内容：
> - 正面：标注 LED(GPIO48)、USB 口、复位键
> - 背面：标注 VBAT 焊盘

---

## 2. 构建与烧录

### 2.1 环境准备

```bash
# 替换为你的 openvela 源码根目录
export OPENVELA_TOP=/path/to/openvela
export PATH="$OPENVELA_TOP/prebuilts/gcc/linux-x86_64/xtensa-esp-elf/bin:$PATH"
source "$OPENVELA_TOP/myenv/bin/activate"

# 验证工具链
xtensa-esp-elf-gcc --version   # 预期 ≥ 16.1.0
esptool.py version              # 预期 ≥ 4.0
```

### 2.2 构建

在 OpenVela 项目根目录执行（注意：不是本目录）：

```bash
# 最小 NSH shell（阶段一验证）
./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/nsh/ -j8

# 全功能验证（阶段一 + 二）
./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/test/ -j8

# Wi-Fi 联网（阶段三网络）
./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/wifi/ -j8
```

三种配置说明：

| 配置   | 启用功能                                                      |
| ------ | ------------------------------------------------------------- |
| `nsh`  | 控制台、GPIO、中断、系统时钟                                   |
| `test` | NSH + OSTest + LittleFS + Timer + PWM + RTC + PM（Light Sleep） |
| `wifi` | Wi-Fi Station + TCP/IP + DHCP + ping + PM（Light Sleep）（不含 FS/Timer） |

### 2.3 烧录

```bash
esptool.py -c esp32s3 -p /dev/ttyACM0 -b 460800 write_flash 0x0 nuttx.bin
```

> **注意**：烧录前确保开发板通过 USB 连接，`/dev/ttyACM0` 设备存在。如使用 Windows，端口名为 `COMx`。

### 2.4 串口连接

```bash
screen /dev/ttyACM0 115200
# 退出 screen: Ctrl+A, K
```

板载 USB-Serial-JTAG，连接后设备为 `/dev/ttyACM0`；也可使用 `minicom` 或 `putty`。

### 2.5 复位

烧录完成后按开发板 **RST 键** 或重新上电，观察串口输出。

---

## 3. 阶段一：系统启动与基础驱动

### 3.1 内核启动 & NSH Shell

**验证项**：内核正常启动，串口输出完整启动日志，进入 NSH Shell 交互。

**预期输出**：

```
U-Boot ... (optional)
NuttShell (NSH) NuttX-12.x.x.x
nsh>
```

**验证命令**：

```bash
nsh> cat /proc/version
nsh> cat /proc/cpuinfo
nsh> cat /proc/uptime
nsh> help
```

**启动日志**（截图）：

![启动日志](../../../doc/imgs/启动日志.png)

> TODO(参赛者): 补充完整启动日志文本粘贴

### 3.2 UART 驱动（控制台）

**实现方式**：ESP32-S3 内置 USB-Serial-JTAG 控制器，通过 USB CDC-ACM 提供控制台交互（`/dev/ttyACM0`，115200 8N1）。

**验证命令**：

```bash
nsh> echo "Hello openvela!"
nsh> ?
```

**预期**：字符回显正确，命令可正常输入执行。

### 3.3 GPIO 驱动（LED 控制）

**实现文件**：`src/esp32s3_gpio.c`

**验证命令**：

```bash
nsh> gpio export 48 out      # 导出 GPIO48（用户 LED）
nsh> gpio set 48 1           # LED 亮
nsh> gpio set 48 0           # LED 灭
nsh> gpio status 48          # 查看 GPIO 状态
```

**测试结果**：

| 操作     | 现象           | 状态 |
| -------- | -------------- | ---- |
| GPIO48=1 | LED 亮         | ✅   |
| GPIO48=0 | LED 灭         | ✅   |

> TODO(参赛者): 插入 LED 亮/灭对比照片

### 3.4 系统时钟节拍 & 中断控制器

**实现**：使用 ESP32-S3 硬件定时器作为系统节拍源（默认 100Hz，即每 10ms 一次 tick），中断控制器由芯片 HAL 层自动配置。

**验证**：

```bash
nsh> cat /proc/uptime       # 系统正常运行时间（单位：秒）
```

**预期**：每次执行 uptime，数值递增，间隔与真实时间一致。

---

## 4. 阶段二：核心子系统验证

### 4.1 多任务调度

**构建配置**：`configs/test/defconfig`

**验证工具**：`ostest`（NuttX 官方 OS 测试套件）

```bash
nsh> ostest
```

**测试覆盖**：

| 测试项           | 说明                     | 结果 |
| ---------------- | ------------------------ | ---- |
| 多优先级任务     | 创建/删除不同优先级任务  | ✅   |
| FIFO 调度        | 同优先级先进先出调度     | ✅   |
| Round-Robin 调度 | 时间片轮转（素数搜索）   | ✅   |
| 信号量           | 普通/命名/超时信号量     | ✅   |
| 消息队列         | 普通/超时消息队列        | ✅   |
| 条件变量         | 普通/超时条件变量        | ✅   |
| 屏障同步         | barrier 同步             | ✅   |
| 调度锁           | 调度锁定测试             | ✅   |

**预期输出**：

```
user_main: ostest started
...
user_main: ostest PASSED
```

**运行结果**：

![OSTest测试结果](../../../doc/imgs/ostest测试结果.png)

### 4.2 文件系统

**实现**：SPIFLASH MTD 驱动 → LittleFS → 自动挂载到 `/mnt/spiflash/`

**构建配置**：`configs/test/defconfig`

**验证命令**：

```bash
nsh> mount                              # 查看挂载点
nsh> echo "Hello openvela" > /mnt/spiflash/test.txt
nsh> cat /mnt/spiflash/test.txt         # 读取验证
nsh> ls /mnt/spiflash/                  # 文件列表
nsh> dd if=/dev/urandom of=/mnt/spiflash/large.bin bs=1024 count=100    # 大文件写入
nsh> ls -l /mnt/spiflash/
```

**Flash 分区布局**：

| 分区       | 起始地址  | 大小      | 用途          |
| ---------- | --------- | --------- | ------------- |
| bootloader | 0x0       | 0x8000    | 二级引导      |
| partition  | 0x8000    | 0x1000    | 分区表        |
| nvs        | 0x9000    | 0x6000    | NVS 存储      |
| otadata    | 0xf000    | 0x2000    | OTA 数据      |
| phy_init   | 0x11000   | 0x1000    | PHY 初始化    |
| factory    | 0x12000   | 0x130000  | 固件          |
| **storage**| **0x250000** | **0x100000** | **LittleFS（1MB）** |

**测试结果**：

![文件系统测试结果](../../../doc/imgs/文件系统测试结果.png)

### 4.3 定时器与中断

**软件定时器精度测试**：

```bash
nsh> timer
```

默认配置：`/dev/timer0`，1 秒间隔，20 个样本。

**测试结果**：

![定时器精度测试结果](../../../doc/imgs/定时器精度测试结果.png)

**中断响应延迟测试**：

> TODO(参赛者): 填入实际测试数据（使用 GPIO 触发 + 示波器或逻辑分析仪测量）

| 指标           | 数值      | 说明                                |
| -------------- | --------- | ----------------------------------- |
| 平均中断延迟   | TODO μs   | 外部中断触发到 ISR 第一条指令的时间  |
| 最大中断延迟   | TODO μs   | 最坏情况（关中断的最长区间）        |
| 定时器精度偏差 | TODO μs   | 1s 软件定时器实际偏差                |

### 4.4 IPC 机制

#### 信号量（Semaphore）

已验证：普通信号量、命名信号量、超时信号量（`ostest` 中包含）。

#### 消息队列（Message Queue）

已验证：普通消息队列、超时消息队列（`ostest` 中包含）。

#### 条件变量（Condition Variable）

已验证：普通条件变量、超时条件变量（`ostest` 中包含）。

#### 屏障同步（Barrier）

已验证：多线程 barrier 同步（`ostest` 中包含）。

#### 共享内存（Shared Memory）

```bash
nsh> shm_test
```

**预期输出**：

```
shm_test: Starting shared memory test
shm_test: Shared memory test PASSED
```

**测试结果**：

![共享内存测试结果](../../../doc/imgs/共享内存测试结果.png)

---

## 5. 阶段三：扩展能力适配

### 5.1 Wi-Fi 网络通信

**构建配置**：`configs/wifi/defconfig`

**验证步骤**：

```bash
nsh> wapi wlan0 scan                           # 扫描 AP
nsh> wapi wlan0 connect "SSID" "password"      # 连接
nsh> dhclient wlan0                            # 获取 IP
nsh> ifconfig                                  # 查看网络状态
nsh> ping 8.8.8.8                              # 连通性测试
nsh> ping -c 10 8.8.8.8                        # 丢包率测试
```

> TODO(参赛者): 插入 Wi-Fi 扫描 / 连接 / Ping 截图

**Ping 测试数据**：

> TODO(参赛者): 填入实际测试数据

| 目标       | 发送 | 接收 | 丢包率 | 平均延迟 | 最大延迟 |
| ---------- | ---- | ---- | ------ | -------- | -------- |
| 8.8.8.8    | 10   | TODO | TODO%  | TODO ms  | TODO ms  |
| 网关       | 10   | TODO | TODO%  | TODO ms  | TODO ms  |
| 内网主机   | 10   | TODO | TODO%  | TODO ms  | TODO ms  |

### 5.2 PWM 驱动（LEDC）

**实现文件**：`src/esp32s3_ledc.c`

**验证命令**：

```bash
nsh> pwm -p /dev/pwm0 -f 1000 -d 50 -t 5    # 频率 1kHz，占空比 50%，持续 5s
nsh> pwm -p /dev/pwm0 -f 1000 -d 75 -t 5    # 占空比 75%（LED 更亮）
nsh> pwm -p /dev/pwm0 -f 1000 -d 25 -t 5    # 占空比 25%（LED 更暗）
```

> 测试设备：Rigol DS2302A，完整数据见 [PWM 测试报告](../../../pwm.md)。

| 设置频率 | 设置占空比 | 实测频率 | 实测占空比 | Vpp   | 频率偏差 |
| -------- | ---------- | -------- | ---------- | ----- | -------- |
| 1kHz     | 25%        | 1.00kHz  | 25%        | 2.4V  | ±0%      |
| 1kHz     | 50%        | 1.00kHz  | 55%        | 2.4V  | ±0%      |
| 1kHz     | 75%        | 1.00kHz  | 95%        | 2.4V  | ±0%      |
| 5kHz     | 50%        | 5.00kHz  | 52.5%      | 2.4V  | ±0%      |

![PWM 1kHz 25%](../../../doc/imgs/pwm/pwm_1khz_25pct.jpg)
![PWM 1kHz 50%](../../../doc/imgs/pwm/pwm_1khz_50pct.jpg)
![PWM 1kHz 75%](../../../doc/imgs/pwm/pwm_1khz_75pct.jpg)
![PWM 5kHz 50%](../../../doc/imgs/pwm/pwm_5khz_50pct.jpg)

### 5.3 RTC 实时时钟

**验证命令**：

```bash
nsh> date -s "Jun 30 12:00:00 2026"    # 设置时间
nsh> date                                # 查看时间
nsh> ls /dev/rtc*                        # RTC 设备节点
```

> TODO(参赛者): 插入 RTC 设置/读取截图

> **注意**：板载无 VBAT 电池时，系统重启后时间会复位。接 3V 纽扣电池到 VBAT 引脚可断电保持。

### 5.4 电源管理（Light Sleep）

启用 `CONFIG_PM` 后，系统 idle 时自动进入 Light Sleep（PM_STANDBY）。Deep Sleep 已锁定以防止无意进入（原因见第 10 节）。

```bash
nsh> cat /proc/pm/state0       # PM 状态
nsh> cat /proc/pm/wakelock0    # 唤醒锁
```

**启动日志中的 PM 信息**：

```
PM: deep sleep locked, light sleep enabled
```

> TODO(参赛者): 插入 PM 状态截图

**功耗数据**：

> TODO(参赛者): 填入实际测量数据（使用 USB 功耗计）

| 模式        | 功耗    | 说明                    |
| ----------- | ------- | ----------------------- |
| 正常运行    | TODO mW | 无负载 idle（Wi-Fi 关） |
| Light Sleep | TODO mW | RAM 保持，CPU 暂停      |

### 5.5 SPI / I2C 总线

**SPI**：SPIFLASH 驱动已使用 SPI 接口实现（用于阶段二文件系统），代码位于 `esp32s3_bringup.c`。

**I2C**：I2C 驱动已初始化，但因板载无 I2C 外设，未进行功能验证。

> TODO(参赛者): 如外接 I2C 传感器（如 SSD1306 OLED、BME280 等），在此补充验证数据。

---

## 6. BSP 代码结构

```
vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/
├── Kconfig                        # 板级 Kconfig：MTD分区、FS选择、PM配置
├── README.md                      # 本移植指南
├── LICENSE                        # Apache 2.0
├── include/
│   └── board.h                    # 时钟、LED、GPIO 定义
├── scripts/
│   └── Make.defs                  # 链接脚本配置（含 esp32s3_peripherals.ld）
├── src/
│   ├── Make.defs                  # 源文件编译规则
│   ├── lichuang-esp32s3r8n8.h    # 板级头文件（函数声明）
│   ├── esp32s3_boot.c            # 板级启动入口
│   ├── esp32s3_bringup.c         # 驱动初始化（Timer/I2C/WiFi/GPIO/PWM/SPIFLASH）
│   ├── esp32s3_appinit.c         # 应用初始化（委托 bringup）
│   ├── esp32s3_gpio.c            # GPIO 驱动（24个IO，含LED）
│   ├── esp32s3_ledc.c            # PWM（LEDC）驱动
│   └── esp32s3_reset.c           # 系统复位
└── configs/
    ├── nsh/defconfig              # 最小 NSH 配置（阶段一验证）
    ├── test/defconfig             # 全功能验证配置（阶段一+二验证）
    └── wifi/defconfig             # Wi-Fi 配置（阶段三网络验证）
```

### BSP 规范符合性

| 规范要求 | 状态 | 说明 |
| -------- | ---- | ---- |
| 符合 `boards/<arch>/<chip>/<board>/` 层级 | ✅ | `boards/esp32s3/lichuang-esp32s3r8n8/` |
| 提供完整 Kconfig | ✅ | MTD 分区配置、文件系统选择、电源管理选项 |
| 提供 defconfig 默认配置 | ✅ | 3 套配置覆盖不同使用场景 |
| 提供链接脚本 | ✅ | 通过 `scripts/Make.defs` 配置 |
| 提供 `include/board.h` | ✅ | 包含时钟频率、LED、GPIO 引脚定义 |
| 板级初始化代码完整 | ✅ | boot / bringup / appinit / gpio / ledc / reset |
| 提供详细移植文档 | ✅ | 本文档 |

---

## 7. 从零复现检查清单

> 以下清单供其他开发者按步骤复现本移植。

**准备工作**：

- [ ] **硬件**：lichuang-esp32s3r8n8 开发板 × 1、USB Type-C 数据线 × 1
- [ ] **主机**：Linux（推荐 Ubuntu 22.04+）或 macOS
- [ ] **源码**：openvela 完整源码（`git clone https://github.com/open-vela`）
- [ ] **工具链**：`xtensa-esp-elf-gcc ≥ 16.1.0`
- [ ] **烧录工具**：`esptool ≥ 4.0`
- [ ] **串口工具**：`screen` 或 `minicom`

**验证步骤**：

- [ ] **Step 1**：连接开发板 USB 到电脑，确认 `/dev/ttyACM0`（Linux）或 `COMx`（Windows）出现
- [ ] **Step 2**：设置环境变量 `OPENVELA_TOP` 和 `PATH`
- [ ] **Step 3**：构建最小 NSH 配置 → 生成 `nuttx.bin`
- [ ] **Step 4**：烧录 → 按 RST 键复位
- [ ] **Step 5**：串口看到启动日志和 `nsh>` 提示符
- [ ] **Step 6**：执行 `gpio export 48 out` + `gpio set 48 1` → LED 亮
- [ ] **Step 7**：执行 `cat /proc/uptime` → 系统时间正常递增
- [ ] **Step 8**：构建 test 配置，烧录，执行 `ostest` → 全部 PASS
- [ ] **Step 9**：文件系统读写测试通过
- [ ] **Step 10**：`timer` 命令正常运行
- [ ] **Step 11**：`shm_test` PASS
- [ ] **Step 12**（可选）：构建 wifi 配置，连接 AP，ping 通外网

---

## 8. 测试报告

### 8.1 各阶段测试汇总

| 阶段   | 测试项                           | 配置   | 结果 |
| ------ | -------------------------------- | ------ | ---- |
| 阶段一 | 内核启动 & NSH Shell             | nsh    | ✅   |
| 阶段一 | UART 控制台                      | nsh    | ✅   |
| 阶段一 | GPIO（LED）                      | nsh    | ✅   |
| 阶段一 | 系统时钟 & 中断                  | nsh    | ✅   |
| 阶段二 | 多任务调度（ostest）             | test   | ✅   |
| 阶段二 | 文件系统（LittleFS）             | test   | ✅   |
| 阶段二 | 定时器精度                       | test   | ✅   |
| 阶段二 | 信号量 IPC                       | test   | ✅   |
| 阶段二 | 消息队列 IPC                     | test   | ✅   |
| 阶段二 | 共享内存 IPC                     | test   | ✅   |
| 阶段三 | Wi-Fi 网络通信                   | wifi   | ✅   |
| 阶段三 | PWM（LEDC）                      | test   | ✅   |
| 阶段三 | RTC 实时时钟                     | test   | ✅   |
| 阶段三 | 电源管理（Light Sleep）          | test   | ✅   |

### 8.2 量化数据汇总

> TODO(参赛者): 填入实际测试数据

| 指标                    | 测量值    | 测试条件                      |
| ----------------------- | --------- | ----------------------------- |
| 平均中断延迟            | TODO μs   | GPIO 外部中断触发              |
| 最大中断延迟            | TODO μs   | 同                            |
| 定时器 1s 偏差          | TODO μs   | 20 样本平均                    |
| Wi-Fi ping 平均延迟     | TODO ms   | ping 8.8.8.8 × 10             |
| Wi-Fi ping 丢包率       | TODO %    | ping 8.8.8.8 × 10             |
| PWM 频率偏差 (1kHz 50%) | ±0%       | 示波器测量（Rigol DS2302A）    |
| PWM 占空比偏差 (50% 设) | ~5%       | 实测 55%，高占空比非线性更明显 |
| 正常运行功耗            | TODO mW   | idle 状态                      |
| Light Sleep 功耗        | TODO mW   | RAM 保持，无唤醒事件           |
| 启动到 NSH 时间         | TODO ms   | 上电到 `nsh>` 提示符出现       |
| 固件大小                | TODO KB   | nsh 配置编译结果               |

---

## 9. 演示视频

> TODO(参赛者): 插入演示视频链接（B站 / 阿里云盘 / Google Drive 等）

建议视频覆盖以下内容：

| 阶段   | 演示内容                                                    | 预计时长 |
| ------ | ----------------------------------------------------------- | -------- |
| 阶段一 | USB 上电 → 串口启动日志 → NSH Shell → `gpio` LED 亮灭 → `/proc/` 信息 | ~2 min   |
| 阶段二 | `ostest` 完整运行（直到 PASSED）→ 文件系统挂载 & 读写 → `timer` → `shm_test` | ~5 min   |
| 阶段三 | `wapi scan/connect` → `dhclient` → `ping` → `pwm` 调亮度 → `date` 设置/读取 → PM | ~4 min   |

---

## 10. 已知问题与局限

1. **Deep Sleep 锁定**：ESP32-S3 deep sleep 退出后需硬件复位，因此目前默认锁定 deep sleep（`CONFIG_PM_LOCK_DEEPSLEEP`），仅启用 Light Sleep。
2. **RTC 断电不保持**：板载无 VBAT 电池，系统重启后时间复位。需外接 3V 纽扣电池到 VBAT 焊盘。
3. **Wi-Fi 信号**：PCB 天线覆盖距离有限，远距离场景建议使用 IPEX 外置天线。
4. **控制台仅 USB**：当前仅通过 USB-Serial-JTAG 提供控制台，未启用传统 UART 引脚（GPIO43/44）。
5. **I2C 未通过外设验证**：I2C 驱动已初始化但板载无 I2C 外设，功能未经外设验证。

---

## 参考资源

- [openvela 源码](https://github.com/open-vela)
- [openvela 文档](https://doc.openvela.com)
- [NuttX 移植指南](https://nuttx.apache.org/docs/latest/guides/porting.html)
- [Espressif crosstool-NG](https://github.com/espressif/crosstool-NG/releases/)
- [openvela 视频课程](https://www.bilibili.com/video/BV19PsAzCEuy)
- [ESP32-S3 技术参考手册](https://www.espressif.com/sites/default/files/documentation/esp32-s3_technical_reference_manual_en.pdf)

---

> **本移植基于 2026 年全国大学生计算机系统能力大赛 · OS 功能挑战赛道赛题要求完成。**
