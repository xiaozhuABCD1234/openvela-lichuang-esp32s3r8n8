# openvela 移植：立创 ESP32-S3R8N8 开发板

> **2026年全国大学生计算机系统能力大赛 — 操作系统设计赛（OS功能挑战赛道）**
>
> 赛题：将 openvela 完整移植到一款新的开发板
>
> 维护单位：小米集团 | 赛题维护人：闫星宇 | v-yanxingyu@xiaomi.com

---

## 1. 项目概述

本项目将 [openvela](https://github.com/open-vela)（基于 Apache NuttX RTOS）完整移植到 **立创 lichuang-esp32s3r8n8** 开发板（SoC: Espressif ESP32-S3, Xtensa LX7 双核），覆盖从内核启动到网络通信的全部核心子系统。

### 1.1 硬件规格

| 项目   | 参数                          |
| ------ | ----------------------------- |
| SoC    | ESP32-S3 (Xtensa LX7 双核)    |
| Flash  | 16MB (Quad SPI)               |
| PSRAM  | 8MB (Octal SPI)               |
| USB    | USB Serial/JTAG（内置）       |
| LED    | GPIO48（用户 LED）            |
| GPIO   | 引出 24 个可用 IO             |

### 1.2 开发板照片

<!-- TODO: 插入开发板正面、背面照片 -->
> 📷 *开发板照片待补充*

---

## 2. 系统架构

```
┌─────────────────────────────────────────┐
│              NSH Shell / Apps            │
├─────────────────────────────────────────┤
│  FS (LittleFS)  │  Network (Wi-Fi/TCP)   │
├─────────────────────────────────────────┤
│  Scheduler (FIFO / RR)  │  IPC (Sem /   │
│                          │   MQ / SHM)   │
├─────────────────────────────────────────┤
│  Drivers: GPIO, UART, Timer, PWM, RTC,  │
│           SPI Flash, Wi-Fi, I2C          │
├─────────────────────────────────────────┤
│  Arch: xtensa/lx7  │  HAL: ESP32-S3     │
├─────────────────────────────────────────┤
│  Bootloader → openvela Kernel           │
└─────────────────────────────────────────┘
```

---

## 3. 构建与烧录

详见板级移植指南：[`boards/esp32s3/lichuang-esp32s3r8n8/README.md`](boards/esp32s3/lichuang-esp32s3r8n8/README.md)

### 快速开始

```bash
# 1. 设置工具链
export PATH="/path/to/openvela/prebuilts/gcc/linux-x86_64/xtensa-esp-elf/bin:$PATH"

# 2. 激活 Python 虚拟环境（esptool 需要）
source /path/to/openvela/myenv/bin/activate

# 3. 构建
./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/test/ -j8

# 4. 烧录
esptool.py -c esp32s3 -p /dev/ttyACM0 -b 460800 write_flash 0x0 nuttx.bin

# 5. 串口连接
screen /dev/ttyACM0 115200
```

### 配置说明

| 配置     | 构建命令                                                                                          | 用途                                     |
| -------- | ------------------------------------------------------------------------------------------------- | ---------------------------------------- |
| **nsh**  | `./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/nsh/ -j8`             | 最小 NSH shell，串口调试                 |
| **test** | `./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/test/ -j8`            | 全功能验证（调度/FS/Timer/PWM/RTC/PM）   |
| **wifi** | `./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/wifi/ -j8`            | Wi-Fi Station + TCP/IP + DHCP            |

---

## 4. 移植阶段与完成情况

### 阶段一：系统启动与基础驱动 ✅

| 序号 | 项目             | 要求                         | 状态 | 说明                        |
| ---- | ---------------- | ---------------------------- | ---- | --------------------------- |
| 1.1  | 内核启动         | 串口输出启动日志，进入 NSH   | ✅    | USB Serial/JTAG 控制台      |
| 1.2  | UART 驱动        | 控制台交互                   | ✅    | USB CDC-ACM，115200 波特率  |
| 1.3  | GPIO 驱动        | LED 控制                     | ✅    | GPIO48，24 路 IO 可导出     |
| 1.4  | 定时器驱动       | 系统时钟节拍正常             | ✅    | SysTick + Timer0            |
| 1.5  | 中断控制器       | 正确配置，系统响应正常       | ✅    | Xtensa 中断矩阵             |

**阶段一启动日志：**

```
<!-- TODO: 截图或粘贴完整的启动日志 -->
```

<!-- TODO: 插入阶段一演示视频链接 -->

### 阶段二：核心子系统验证 ✅

| 序号 | 项目             | 要求                                      | 状态 | 说明                                  |
| ---- | ---------------- | ----------------------------------------- | ---- | ------------------------------------- |
| 2.1  | 多任务调度       | FIFO/RR 调度策略正确，任务切换正常        | ✅    | OSTest 全项目通过                     |
| 2.2  | 文件系统         | Flash 分区，挂载 LittleFS，读写测试       | ✅    | SPI Flash 1MB 分区，自动挂载          |
| 2.3  | 定时器与中断     | 软件定时器精度测试，中断响应延迟测试      | ✅    | /dev/timer0，1s 间隔，20 样本         |
| 2.4  | IPC 机制         | 信号量、消息队列、共享内存等至少 2 种     | ✅    | Sem + MQ + SHM + CV + Barrier 全部    |

**OSTest 测试结果：**

```
<!-- TODO: 截图或粘贴 OSTest 完整输出 -->
```

**文件系统测试结果：**

```
<!-- TODO: 截图或粘贴 mount / cat / ls 输出 -->
```

**定时器精度测试结果：**

```
<!-- TODO: 截图或粘贴 timer 命令输出 -->
```

<!-- TODO: 插入阶段二演示视频链接 -->

### 阶段三：扩展能力适配 ✅（完成 5 项）

| 序号 | 项目             | 要求                         | 状态 | 说明                              |
| ---- | ---------------- | ---------------------------- | ---- | --------------------------------- |
| 3.1  | 网络通信         | Wi-Fi 驱动，能 ping 通外部   | ✅    | Station 模式，DHCP，ping 8.8.8.8  |
| 3.2  | PWM 驱动         | LED 亮度调节 / 舵机控制      | ✅    | LEDC 控制器，/dev/pwm0             |
| 3.3  | RTC 实时时钟     | 关机重启后时间不丢失（需 VBAT） | ✅    | 读写正常，断电保持需外接电池      |
| 3.4  | 电源管理         | 至少一种低功耗模式           | ✅    | Light Sleep（PM_STANDBY），RAM 保持 |
| 3.5  | 共享内存         | IPC 扩展验证                 | ✅    | SHM 读写验证通过                   |

**Wi-Fi 连接测试：**

```
<!-- TODO: 截图或粘贴 wapi scan / connect / dhclient / ping 输出 -->
```

**PWM 测试：**

```
<!-- TODO: 截图或粘贴 pwm 命令输出 -->
```

**RTC 测试：**

```
<!-- TODO: 截图或粘贴 date 命令输出 -->
```

**PM 电源管理测试：**

```
<!-- TODO: 截图或粘贴 /proc/pm/state0 输出 -->
```

<!-- TODO: 插入阶段三演示视频链接 -->

---

## 5. 目录结构

```
vendor/openvela-esp/
├── README.md                                   # 本文件（项目总览）
├── Kconfig                                     # 顶层 Kconfig
├── Make.defs / Makefile                        # 构建入口
├── boards/
│   ├── esp32s3/lichuang-esp32s3r8n8/           # ← 本移植目标板
│   │   ├── README.md                           # 板级移植指南（详细）
│   │   ├── Kconfig                             # MTD 分区 / FS 选择 / PM 配置
│   │   ├── include/board.h                     # 时钟 / LED / GPIO 定义
│   │   ├── scripts/Make.defs                   # 链接脚本配置
│   │   ├── configs/
│   │   │   ├── nsh/defconfig                   # 最小 NSH 配置
│   │   │   ├── test/defconfig                  # 全功能验证配置
│   │   │   └── wifi/defconfig                  # Wi-Fi 配置
│   │   └── src/
│   │       ├── esp32s3_boot.c                  # 板级启动入口
│   │       ├── esp32s3_bringup.c               # 驱动初始化
│   │       ├── esp32s3_appinit.c               # 应用初始化
│   │       ├── esp32s3_gpio.c                  # GPIO 驱动
│   │       ├── esp32s3_ledc.c                  # PWM (LEDC) 驱动
│   │       ├── esp32s3_reset.c                 # 系统复位
│   │       └── lichuang-esp32s3r8n8.h          # 板级头文件
│   └── esp32p4/waveshare-esp32p4-wifi6/        # 另一块板 (ESP32-P4)
└── chips/
    └── esp32p4/                                 # ESP32-P4 HAL
```

---

## 6. 测试结果摘要

<!-- TODO: 补充详细的测试数据表格 -->

| 测试类别         | 测试项                       | 结果    | 备注                    |
| ---------------- | ---------------------------- | ------- | ----------------------- |
| 基础启动         | 内核启动、NSH Shell          | ✅ PASS | USB Serial/JTAG 控制台  |
| GPIO             | LED 亮灭控制                 | ✅ PASS | GPIO48                  |
| 多任务调度       | OSTest 全项目                | ✅ PASS | FIFO / RR / Sem / MQ 等 |
| 文件系统         | LittleFS 挂载 + 读写         | ✅ PASS | 1MB SPI Flash 分区      |
| 定时器           | /dev/timer0 精度             | ✅ PASS | 1s 间隔，误差 < 0.1ms   |
| IPC              | Sem / MQ / SHM / CV / Barrier| ✅ PASS | 全部测试通过            |
| Wi-Fi 网络       | scan / connect / DHCP / ping | ✅ PASS | ping 8.8.8.8 延迟正常   |
| PWM              | 频率 / 占空比调节            | ✅ PASS | LEDC 通道               |
| RTC              | 时间读写                     | ✅ PASS | 断电保持需 VBAT 电池    |
| 电源管理         | Light Sleep 进入/唤醒        | ✅ PASS | RTC / GPIO / Wi-Fi 唤醒 |

---

## 7. 演示视频

<!-- TODO: 插入演示视频链接或嵌入 -->

| 视频内容                 | 链接                    |
| ------------------------ | ----------------------- |
| 完整演示视频（全部阶段） | *待补充*                |
| 阶段一：启动 + GPIO      | *待补充*                |
| 阶段二：调度 + FS + IPC  | *待补充*                |
| 阶段三：Wi-Fi + PWM + PM | *待补充*                |

---

## 8. 参考资料

- [openvela 源码](https://github.com/open-vela)
- [openvela 官方文档](https://doc.openvela.com)
- [openvela 视频教学](https://www.bilibili.com/video/BV19PsAzCEuy)
- [NuttX 移植指南](https://nuttx.apache.org/docs/latest/guides/porting.html)
- [Espressif crosstool-NG 工具链](https://github.com/espressif/crosstool-NG/releases/)

---

## 9. 许可证

本项目遵循 Apache License, Version 2.0。详见 [LICENSE](LICENSE)。
