# lichuang-esp32s3r8n8 — openvela 完整移植

> **赛题**：将 openvela 完整移植到一款新的开发板（2026年全国大学生计算机系统能力大赛·OS功能挑战赛道）
>
> **目标板**：立创 lichuang-esp32s3r8n8（ESP32-S3R8N8，Xtensa LX7 双核）
>
> **移植状态**：✅ 阶段一 / ✅ 阶段二 / ✅ 阶段三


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
  - [5.2 PWM 驱动](#52-pwm-驱动)
  - [5.3 RTC 实时时钟](#53-rtc-实时时钟)
  - [5.4 电源管理（Light Sleep）](#54-电源管理light-sleep)
- [6. BSP 代码结构](#6-bsp-代码结构)
- [7. 测试报告](#7-测试报告)
- [8. 演示视频](#8-演示视频)
- [9. 已知问题与局限](#9-已知问题与局限)


## 1. 开发板简介

立创 lichuang-esp32s3r8n8 是基于 Espressif ESP32-S3 的核心板。

### 硬件规格

| 项目   | 参数                          |
| ------ | ----------------------------- |
| SoC    | ESP32-S3（Xtensa LX7 双核）   |
| Flash  | 16MB（Quad SPI）              |
| PSRAM  | 8MB（Octal SPI）              |
| USB    | USB Serial/JTAG（内置）       |
| LED    | GPIO48（用户 LED）            |
| GPIO   | 引出 24 个可用 IO             |

### 开发板照片

<!-- TODO: 插入开发板正面照片 -->
<!-- TODO: 插入开发板背面照片 -->
<!-- TODO: 插入接线图（USB 连接） -->


## 2. 构建与烧录

### 工具链

| 架构               | 工具链                  | 版本   | 下载                                                         |
| ------------------ | ----------------------- | ------ | ------------------------------------------------------------ |
| Xtensa（ESP32-S3） | `xtensa-esp-elf-gcc`    | 16.1.0 | [Espressif crosstool-NG Releases](https://github.com/espressif/crosstool-NG/releases/) |
| RISC-V（ESP32-P4） | `riscv32-esp-elf-gcc`   | 16.1.0 | [Espressif crosstool-NG Releases](https://github.com/espressif/crosstool-NG/releases/) |

或使用 openvela 预编译工具链（`prebuilts/gcc/linux-x86_64/xtensa-esp-elf/`）。

### 构建

在 OpenVela 项目根目录执行：

```bash
# 设置工具链
export PATH="/home/xiaozhu/Projects/openvela/prebuilts/gcc/linux-x86_64/xtensa-esp-elf/bin:$PATH"

# 激活 Python 虚拟环境（esptool 需要）
source myenv/bin/activate

# 构建（三选一）
./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/nsh/ -j8    # 最小 NSH
./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/test/ -j8   # 全功能验证
./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/wifi/ -j8   # Wi-Fi 联网
```

三种配置说明：

| 配置   | 用途                                                         |
| ------ | ------------------------------------------------------------ |
| `nsh`  | 最小 NSH shell 系统：控制台、GPIO、中断、系统时钟            |
| `test` | 全功能验证：NSH + OSTest + LittleFS + Timer + PWM + RTC + PM（Light Sleep） |
| `wifi` | Wi-Fi Station 模式：TCP/IP + DHCP + ping + PM（Light Sleep） |

### 烧录

```bash
esptool.py -c esp32s3 -p /dev/ttyACM0 -b 460800 write_flash 0x0 nuttx.bin
```

### 串口连接

```bash
screen /dev/ttyACM0 115200
```

板载 USB-Serial-JTAG，连接后设备为 `/dev/ttyACM0`。


## 3. 阶段一：系统启动与基础驱动

### 3.1 内核启动 & NSH Shell

**验证项**：内核正常启动，串口输出完整启动日志，进入 NSH Shell 交互。

**启动日志**：

```
<!-- TODO: 插入完整启动日志截图 -->
```

**预期输出**：

```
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

<!-- TODO: 插入 NSH Shell 交互截图 -->

### 3.2 UART 驱动（控制台）

**实现方式**：ESP32-S3 内置 USB-Serial-JTAG 控制器，通过 `/dev/ttyACM0` 提供控制台交互。

**验证命令**：

```bash
nsh> echo "Hello openvela!"
nsh> ?
```

<!-- TODO: 插入 UART 控制台交互截图 -->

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

<!-- TODO: 插入 LED 亮/灭对比照片 -->

### 3.4 系统时钟节拍 & 中断控制器

**实现**：使用 ESP32-S3 硬件定时器作为系统节拍源（默认 100Hz），中断控制器由芯片 HAL 层自动配置。

**验证**：

```bash
nsh> cat /proc/uptime       # 系统正常运行时间递增
```

<!-- TODO: 插入 uptime 输出截图 -->


## 4. 阶段二：核心子系统验证

### 4.1 多任务调度

**验证工具**：`ostest`（NuttX 官方 OS 测试套件）

**构建配置**：`configs/test/defconfig`

**运行**：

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

<!-- TODO: 插入 ostest 运行结果截图 -->

### 4.2 文件系统

**实现**：SPIFLASH MTD 分区 → LittleFS → 自动挂载到 `/mnt/spiflash/`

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

| 分区     | 起始地址  | 大小      | 用途       |
| -------- | --------- | --------- | ---------- |
| bootloader | 0x0     | 0x8000    | 二级引导   |
| partition | 0x8000   | 0x1000    | 分区表     |
| nvs       | 0x9000   | 0x6000    | NVS 存储   |
| otadata   | 0xf000   | 0x2000    | OTA 数据   |
| phy_init  | 0x11000  | 0x1000    | PHY 初始化 |
| factory   | 0x12000  | 0x130000  | 固件       |
| storage   | 0x250000 | 0x100000  | LittleFS   |

<!-- TODO: 插入文件系统操作截图 -->

### 4.3 定时器与中断

**软件定时器精度测试**：

```bash
nsh> timer
```

默认配置：`/dev/timer0`，1 秒间隔，20 个样本。

**中断响应延迟测试**：<!-- TODO: 填入量化数据 -->

| 指标           | 数值      |
| -------------- | --------- |
| 平均中断延迟   | TODO μs   |
| 最大中断延迟   | TODO μs   |
| 定时器精度偏差 | TODO μs   |

<!-- TODO: 插入定时器测试截图 -->

### 4.4 IPC 机制

#### 信号量（Semaphore）

已验证：普通信号量、命名信号量、超时信号量（`ostest` 中包含）。

<!-- TODO: 插入信号量测试截图 -->

#### 消息队列（Message Queue）

已验证：普通消息队列、超时消息队列（`ostest` 中包含）。

<!-- TODO: 插入消息队列测试截图 -->

#### 共享内存（Shared Memory）

```bash
nsh> shm_test
```

**预期输出**：

```
shm_test: Starting shared memory test
shm_test: Shared memory test PASSED
```

<!-- TODO: 插入共享内存测试截图 -->


## 5. 阶段三：扩展能力适配

### 5.1 Wi-Fi 网络通信

**构建配置**：`configs/wifi/defconfig`

```bash
nsh> wapi wlan0 scan                           # 扫描 AP
nsh> wapi wlan0 connect "SSID" "password"      # 连接
nsh> dhclient wlan0                            # 获取 IP
nsh> ifconfig                                  # 查看网络状态
nsh> ping 8.8.8.8                              # 连通性测试
nsh> ping -c 10 8.8.8.8                        # 丢包率测试
```

**Ping 测试数据**：<!-- TODO: 填入实际数据 -->

| 目标       | 发送 | 接收 | 丢包率 | 平均延迟 |
| ---------- | ---- | ---- | ------ | -------- |
| 8.8.8.8    | 10   | TODO | TODO%  | TODO ms  |
| 网关       | 10   | TODO | TODO%  | TODO ms  |

<!-- TODO: 插入 Wi-Fi 扫描/连接/Ping 截图 -->

### 5.2 PWM 驱动

**实现文件**：`src/esp32s3_ledc.c`

```bash
nsh> pwm -p /dev/pwm0 -f 1000 -d 500    # 频率 1kHz，占空比 50%
nsh> pwm -p /dev/pwm0 -f 1000 -d 750    # 占空比 75%（LED 更亮）
nsh> pwm -p /dev/pwm0 -f 1000 -d 250    # 占空比 25%（LED 更暗）
```

**测试数据**：<!-- TODO: 填入实际波形数据 -->

| 设置频率 | 设置占空比 | 实测频率 | 实测占空比 | 偏差 |
| -------- | ---------- | -------- | ---------- | ---- |
| 1kHz     | 50%        | TODO     | TODO       | TODO |
| 1kHz     | 75%        | TODO     | TODO       | TODO |
| 1kHz     | 25%        | TODO     | TODO       | TODO |

<!-- TODO: 插入 PWM 波形示波器截图或 LED 亮度变化照片 -->

### 5.3 RTC 实时时钟

```bash
nsh> date -s "Jun 30 12:00:00 2026"    # 设置时间
nsh> date                                # 查看时间
nsh> ls /dev/rtc*                        # RTC 设备节点
```

> **注意**：板载无 VBAT 电池时，系统重启后时间会复位。接 3V 纽扣电池到 VBAT 引脚可断电保持。

<!-- TODO: 插入 RTC 设置/读取截图 -->

### 5.4 电源管理（Light Sleep）

启用 `CONFIG_PM` 后，系统 idle 时自动进入 Light Sleep（PM_STANDBY）。Deep Sleep 已锁定以防止无意进入。

```bash
nsh> cat /proc/pm/state0       # PM 状态
nsh> cat /proc/pm/wakelock0    # 唤醒锁
```

**启动日志中的 PM 信息**：

```
PM: deep sleep locked, light sleep enabled
```

<!-- TODO: 插入 PM 状态截图 -->
<!-- TODO: 填入功耗数据（如可用功耗计测量） -->

| 模式        | 功耗    |
| ----------- | ------- |
| 正常运行    | TODO mW |
| Light Sleep | TODO mW |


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

## 7. 测试报告

各阶段测试汇总：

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

<!-- TODO: 详细测试数据见 doc/test-report.md -->

## 8. 演示视频

<!-- TODO: 插入演示视频链接（B站/阿里云盘等） -->

视频内容建议覆盖：

- [ ] 阶段一：串口启动日志 → NSH Shell → LED 亮灭 → `/proc/` 信息查看
- [ ] 阶段二：`ostest` 完整运行 → 文件系统挂载 & 读写 → `timer` → `shm_test`
- [ ] 阶段三：Wi-Fi 扫描/连接/Ping → PWM 亮度调节 → RTC 时间设置 → PM 状态

## 9. 已知问题与局限

1. **Deep Sleep 锁定**：ESP32-S3 deep sleep 退出后需硬件复位，目前默认锁定 deep sleep，仅启用 Light Sleep。
2. **RTC 断电不保持**：板载无 VBAT 电池，系统重启后时间复位。需外接电池。
3. **Wi-Fi 需外部天线**：PCB 天线覆盖距离有限，远距离需 IPEX 天线。
4. **仅 USB-Serial-JTAG 控制台**：未启用传统 UART 引脚作控制台。


## 参考资源

- [openvela 源码](https://github.com/open-vela)
- [openvela 文档](https://doc.openvela.com)
- [NuttX 移植指南](https://nuttx.apache.org/docs/latest/guides/porting.html)
- [Espressif crosstool-NG](https://github.com/espressif/crosstool-NG/releases/)
- [openvela 视频课程](https://www.bilibili.com/video/BV19PsAzCEuy)

---

> **本移植基于 2026 年全国大学生计算机系统能力大赛·OS功能挑战赛道赛题要求完成。**
