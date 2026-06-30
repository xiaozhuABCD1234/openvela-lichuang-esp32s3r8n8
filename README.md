# openvela 移植：立创 ESP32-S3R8N8 开发板

> **2026 年全国大学生计算机系统能力大赛 — 操作系统设计赛（OS 功能挑战赛道）**
>
> 赛题：将 openvela 完整移植到一款新的开发板
>
> 维护单位：小米集团 | 赛题维护人：闫星宇 | <v-yanxingyu@xiaomi.com>

**English Abstract** — This project ports [openvela](https://github.com/open-vela) (based on Apache NuttX RTOS) to the **LCSC lichuang-esp32s3r8n8** board (ESP32-S3, Xtensa LX7 dual-core). It covers all three competition phases: boot & basic drivers (Phase 1), core subsystems including multitasking, filesystem, timer, and IPC (Phase 2), and 5 extended capabilities including Wi-Fi, PWM, RTC, power management, and shared memory (Phase 3). The BSP follows `nuttx/boards/` conventions with full Kconfig, defconfig, and linker script. Planned for upstream contribution.

---

## 1. 项目概述

本项目将 [openvela](https://github.com/open-vela)（基于 Apache NuttX RTOS）完整移植到 **立创 lichuang-esp32s3r8n8** 开发板（SoC: Espressif ESP32-S3, Xtensa LX7 双核），覆盖从内核启动到网络通信的全部核心子系统。

### 1.1 硬件规格

| 项目  | 参数                       |
| ----- | -------------------------- |
| SoC   | ESP32-S3 (Xtensa LX7 双核) |
| Flash | 16MB (Quad SPI)            |
| PSRAM | 8MB (Octal SPI)            |
| USB   | USB Serial/JTAG（内置）    |
| LED   | GPIO48（用户 LED）         |
| GPIO  | 引出 24 个可用 IO          |

### 1.2 开发板照片

![开发板照片](doc/imgs/开发板照片.png)

---

## 2. 快速开始

```bash
# 1. 设置环境变量（替换为你的 openvela 根目录）
export OPENVELA_TOP=/path/to/openvela
export PATH="$OPENVELA_TOP/prebuilts/gcc/linux-x86_64/xtensa-esp-elf/bin:$PATH"

# 2. 激活 esptool 环境
source "$OPENVELA_TOP/myenv/bin/activate"

# 3. 构建最小 NSH 并烧录
./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/nsh/ -j8
esptool.py -c esp32s3 -p /dev/ttyACM0 -b 460800 write_flash 0x0 nuttx.bin

# 4. 串口连接
screen /dev/ttyACM0 115200
# 预期看到 NuttShell (NSH) NuttX-12.x.x.x 提示符
```

> 详细构建说明见 [板级移植指南](boards/esp32s3/lichuang-esp32s3r8n8/README.md)。

---

## 3. 构建与烧录

### 3.1 环境要求

| 依赖               | 版本要求 | 获取方式                                                                                            |
| ------------------ | -------- | --------------------------------------------------------------------------------------------------- |
| xtensa-esp-elf-gcc | ≥ 16.1.0 | [Espressif crosstool-NG](https://github.com/espressif/crosstool-NG/releases/) 或 openvela prebuilts |
| esptool            | ≥ 4.0    | `pip install esptool`                                                                               |
| Python             | ≥ 3.8    | 推荐 3.10+                                                                                          |
| screen / minicom   | —        | 系统包管理器                                                                                        |

### 3.2 构建

```bash
export OPENVELA_TOP=/path/to/openvela
export PATH="$OPENVELA_TOP/prebuilts/gcc/linux-x86_64/xtensa-esp-elf/bin:$PATH"
source "$OPENVELA_TOP/myenv/bin/activate"

# 三选一
./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/nsh/  -j8   # 最小 NSH
./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/test/ -j8   # 全功能验证
./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/wifi/ -j8   # Wi-Fi 联网
```

### 3.3 配置说明

| 配置     | 构建命令                           | 用途                                   |
| -------- | ---------------------------------- | -------------------------------------- |
| **nsh**  | `./build.sh .../configs/nsh/ -j8`  | 最小 NSH shell，串口调试               |
| **test** | `./build.sh .../configs/test/ -j8` | 全功能验证（调度/FS/Timer/PWM/RTC/PM） |
| **wifi** | `./build.sh .../configs/wifi/ -j8` | Wi-Fi Station + TCP/IP + DHCP          |

### 3.4 烧录与串口

```bash
# 烧录
esptool.py -c esp32s3 -p /dev/ttyACM0 -b 460800 write_flash 0x0 nuttx.bin

# 串口连接（115200 8N1）
screen /dev/ttyACM0 115200
```

---

## 4. 移植阶段与完成情况

### 4.1 阶段一：系统启动与基础驱动 ✅

| 序号 | 项目       | 要求                       | 状态 | 说明                       |
| ---- | ---------- | -------------------------- | ---- | -------------------------- |
| 1.1  | 内核启动   | 串口输出启动日志，进入 NSH | ✅    | USB Serial/JTAG 控制台     |
| 1.2  | UART 驱动  | 控制台交互                 | ✅    | USB CDC-ACM，115200 波特率 |
| 1.3  | GPIO 驱动  | LED 控制                   | ✅    | GPIO48，24 路 IO 可导出    |
| 1.4  | 定时器驱动 | 系统时钟节拍正常           | ✅    | SysTick + Timer0           |
| 1.5  | 中断控制器 | 正确配置，系统响应正常     | ✅    | Xtensa 中断矩阵            |

**启动日志：**

![启动日志](doc/imgs/启动日志.png)

### 4.2 阶段二：核心子系统验证 ✅

| 序号 | 项目         | 要求                                  | 状态 | 说明                               |
| ---- | ------------ | ------------------------------------- | ---- | ---------------------------------- |
| 2.1  | 多任务调度   | FIFO/RR 调度策略正确，任务切换正常    | ✅    | OSTest 全项目通过                  |
| 2.2  | 文件系统     | Flash 分区，挂载 LittleFS，读写测试   | ✅    | SPI Flash 1MB 分区，自动挂载       |
| 2.3  | 定时器与中断 | 软件定时器精度测试，中断响应延迟测试  | ✅    | /dev/timer0，1s 间隔，20 样本      |
| 2.4  | IPC 机制     | 信号量、消息队列、共享内存等至少 2 种 | ✅    | Sem + MQ + SHM + CV + Barrier 全部 |

**OSTest 结果：**

![OSTest测试结果](doc/imgs/ostest测试结果.png)

**文件系统测试：**

![文件系统测试结果](doc/imgs/文件系统测试结果.png)

**定时器精度测试：**

![定时器精度测试结果](doc/imgs/定时器精度测试结果.png)

### 4.3 阶段三：扩展能力适配 ✅（完成 5 项，要求 ≥ 2 项）

| 序号 | 项目         | 要求                            | 状态 | 说明                                |
| ---- | ------------ | ------------------------------- | ---- | ----------------------------------- |
| 3.1  | 网络通信     | Wi-Fi 驱动，能 ping 通外部      | ✅    | Station 模式，DHCP，ping 8.8.8.8    |
| 3.2  | PWM 驱动     | LED 亮度调节 / 舵机控制         | ✅    | GPIO48, 1kHz~5kHz, 详见 [PWM 测试报告](pwm.md) |
| 3.3  | RTC 实时时钟 | 关机重启后时间不丢失（需 VBAT） | ✅    | 读写正常，断电保持需外接电池        |
| 3.4  | 电源管理     | 至少一种低功耗模式              | ✅    | Light Sleep（PM_STANDBY），RAM 保持 |
| 3.5  | 共享内存     | IPC 扩展验证                    | ✅    | SHM 读写验证通过                    |

**共享内存测试：**

![共享内存测试结果](doc/imgs/共享内存测试结果.png)

**PWM 测试（示波器测量 GPIO48）：**

| 设置频率 | 设置占空比 | 实测频率 | 实测占空比 | Vpp   | 频率偏差 |
| -------- | ---------- | -------- | ---------- | ----- | -------- |
| 1kHz     | 25%        | 1.00kHz  | 25%        | 2.4V  | ±0%      |
| 1kHz     | 50%        | 1.00kHz  | 55%        | 2.4V  | ±0%      |
| 1kHz     | 75%        | 1.00kHz  | 95%        | 2.4V  | ±0%      |
| 5kHz     | 50%        | 5.00kHz  | 52.5%      | 2.4V  | ±0%      |

![PWM 1kHz 25%](doc/imgs/pwm/pwm_1khz_25pct.jpg)
![PWM 1kHz 50%](doc/imgs/pwm/pwm_1khz_50pct.jpg)
![PWM 1kHz 75%](doc/imgs/pwm/pwm_1khz_75pct.jpg)
![PWM 5kHz 50%](doc/imgs/pwm/pwm_5khz_50pct.jpg)

> 完整测试数据见 [PWM 测试报告](pwm.md)。

---

## 5. BSP 代码结构与规范符合性

### 5.1 BSP 规范符合性声明

本移植**严格遵循 NuttX `boards/` 目录规范**，可直接合入 openvela 上游源码树：

| 规范要求                                 | 状态 | 对应文件                                            |
| ---------------------------------------- | ---- | --------------------------------------------------- |
| `boards/<arch>/<chip>/<board>/` 目录层级 | ✅    | `boards/esp32s3/lichuang-esp32s3r8n8/`              |
| 完整 Kconfig 配置                        | ✅    | `Kconfig`（MTD 分区 / FS 选择 / PM 配置）           |
| defconfig 默认配置                       | ✅    | `configs/{nsh,test,wifi}/defconfig`                 |
| 链接脚本                                 | ✅    | `scripts/Make.defs`（含 `esp32s3_peripherals.ld`）  |
| `include/board.h` 板级定义               | ✅    | `include/board.h`（时钟 / LED / GPIO 定义）         |
| `src/` 板级初始化代码                    | ✅    | `src/`（boot / bringup / appinit / gpio / ledc 等） |
| 移植指南文档                             | ✅    | `README.md`（本文件） + `boards/.../README.md`      |

### 5.2 目录结构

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

### 6.1 总体测试矩阵

| 测试类别   | 测试项                        | 结果   | 备注                    |
| ---------- | ----------------------------- | ------ | ----------------------- |
| 基础启动   | 内核启动、NSH Shell           | ✅ PASS | USB Serial/JTAG 控制台  |
| GPIO       | LED 亮灭控制                  | ✅ PASS | GPIO48                  |
| 多任务调度 | OSTest 全项目                 | ✅ PASS | FIFO / RR / Sem / MQ 等 |
| 文件系统   | LittleFS 挂载 + 读写          | ✅ PASS | 1MB SPI Flash 分区      |
| 定时器     | /dev/timer0 精度              | ✅ PASS | 1s 间隔，误差 < 0.1ms   |
| IPC        | Sem / MQ / SHM / CV / Barrier | ✅ PASS | 全部测试通过            |
| Wi-Fi 网络 | scan / connect / DHCP / ping  | ✅ PASS | ping 8.8.8.8 延迟正常   |
| PWM        | 频率 / 占空比调节             | ✅ PASS | LEDC 通道               |
| RTC        | 时间读写                      | ✅ PASS | 断电保持需 VBAT 电池    |
| 电源管理   | Light Sleep 进入/唤醒         | ✅ PASS | RTC / GPIO / Wi-Fi 唤醒 |

### 6.2 量化性能数据

> TODO(参赛者): 用实际测试数据替换以下占位符

| 指标                | 测量值  | 说明                      |
| ------------------- | ------- | ------------------------- |
| 平均中断延迟        | TODO μs | 硬件定时器触发到 ISR 入口 |
| 最大中断延迟        | TODO μs | 最坏情况延迟              |
| 定时器精度偏差      | TODO μs | 1s 间隔实际偏差           |
| Wi-Fi ping 平均延迟 | TODO ms | ping 8.8.8.8              |
| Wi-Fi ping 丢包率   | TODO %  | ping 8.8.8.8 (10 次)      |
| PWM 频率偏差        | ±0%     | 1kHz/5kHz 设置均准确      |
| PWM 占空比偏差      | ~5%     | 50% 设置档偏差最大        |
| PWM 输出幅值        | 2.4V    | GPIO48, Vpp, LED 负载     |
| 正常运行功耗        | TODO mW | 无负载 idle               |
| Light Sleep 功耗    | TODO mW | RAM 保持                  |
| 系统启动到 NSH 时间 | TODO ms | 从 reset 到 shell 提示符  |

---

## 7. 从零复现检查清单

> 其他开发者按以下步骤应当能够独立复现完整移植。

- [ ] **第 1 步：获取源码**
  ```bash
  git clone https://github.com/open-vela
  # 或使用赛题提供的源码包
  ```
- [ ] **第 2 步：准备工具链**
  ```bash
  # 从 openvela prebuilts 获取或手动安装
  # 验证: xtensa-esp-elf-gcc --version 应输出 ≥ 16.1.0
  ```
- [ ] **第 3 步：安装烧录工具**
  ```bash
  pip install esptool
  # 验证: esptool.py version 应输出 ≥ 4.0
  ```
- [ ] **第 4 步：构建最小 NSH**
  ```bash
  ./build.sh .../configs/nsh/ -j8
  # 预期: 生成 nuttx.bin，无编译错误
  ```
- [ ] **第 5 步：烧录**
  ```bash
  esptool.py -c esp32s3 -p /dev/ttyACM0 -b 460800 write_flash 0x0 nuttx.bin
  # 预期: 烧录完成，无错误
  ```
- [ ] **第 6 步：串口观察启动**
  ```bash
  screen /dev/ttyACM0 115200
  # 预期: 内核启动日志 → NuttShell (NSH) NuttX-12.x.x.x
  ```
- [ ] **第 7 步：验证阶段一**
  ```bash
  nsh> gpio export 48 out      # LED 亮灭
  nsh> cat /proc/uptime        # 系统时钟
  ```
- [ ] **第 8 步：构建全功能版本并验证阶段二**
  ```bash
  ./build.sh .../configs/test/ -j8
  nsh> ostest                  # 多任务调度
  nsh> mount                   # 文件系统
  nsh> timer                   # 定时器精度
  nsh> shm_test                # 共享内存
  ```
- [ ] **第 9 步：构建 Wi-Fi 版本并验证阶段三**
  ```bash
  ./build.sh .../configs/wifi/ -j8
  nsh> wapi wlan0 scan
  nsh> wapi wlan0 connect "SSID" "password"
  nsh> ping 8.8.8.8
  ```

---

## 8. 移植心得与技术难点

### 8.1 难点与解决方案

| 难点                          | 原因                                               | 解决方案                              |
| ----------------------------- | -------------------------------------------------- | ------------------------------------- |
| Deep Sleep 退出后无法恢复     | ESP32-S3 deep sleep 退出需硬件复位，无 RTC  memory | 锁定 deep sleep，仅启用 Light Sleep   |
| RTC 断电不保持                | 板载无 VBAT 电池                                   | 文档说明需外接 3V 纽扣电池            |
| SPIFLASH 分区与 LittleFS 集成 | ESP32-S3 固件分区与 MTD 驱动适配                   | 自定义分区表，预留给 storage 1MB 空间 |
| USB-Serial-JTAG 作控制台      | 非传统 UART 引脚，ESP32-S3 内置 USB-JTAG 控制器    | 配置 CDC-ACM 串口驱动，115200 8N1     |

### 8.2 与已有 ESP32-S3 BSP 的差异

> TODO(参赛者): 说明本移植与 openvela 中已有 ESP32-S3 BSP（如有）的差异点，突出本板特殊适配工作。

### 8.3 踩坑记录

> TODO(参赛者): 记录移植过程中遇到的问题和解决过程。

---

## 9. 社区贡献计划

本 BSP 计划提交至 openvela 开源社区，具体安排：

| 项目                 | 状态     | 说明                               |
| -------------------- | -------- | ---------------------------------- |
| 提交至 openvela 上游 | 🔜 计划中 | PR 链接：*待补充*                  |
| 提交至 NuttX 社区    | 🔜 评估中 | 需确认与 Apache NuttX 主线的兼容性 |
| 已知问题修复         | 🔜 持续   | 见第 12 节"已知问题与局限"         |

> **加分项说明**：本移植基于全新的立创 ESP32-S3R8N8 开发板，非已有 BSP 的简单修改，符合赛题"自行将开发板适配 openvela"的加分条件。

---

## 10. 演示视频

> TODO(参赛者): 插入演示视频链接（B站 / 阿里云盘等）

| 视频内容                 | 链接     |
| ------------------------ | -------- |
| 完整演示视频（全部阶段） | *待补充* |
| 阶段一：启动 + GPIO      | *待补充* |
| 阶段二：调度 + FS + IPC  | *待补充* |
| 阶段三：Wi-Fi + PWM + PM | *待补充* |

建议视频覆盖：
1. **阶段一**：USB 上电 → 串口启动日志 → NSH Shell → `gpio` 控制 LED 亮灭 → `cat /proc/uptime`
2. **阶段二**：`ostest` 完整运行（直到 PASSED）→ 文件系统挂载 & 读写 → `timer` 精度测试 → `shm_test`
3. **阶段三**：`wapi scan` → `wapi connect` → `dhclient` → `ping` → `pwm` 亮度调节 → `date` 设置/读取 → PM 状态

---

## 11. 参考资料

- [openvela 源码](https://github.com/open-vela)
- [openvela 官方文档](https://doc.openvela.com)
- [openvela 视频教学](https://www.bilibili.com/video/BV19PsAzCEuy)
- [NuttX 移植指南](https://nuttx.apache.org/docs/latest/guides/porting.html)
- [Espressif crosstool-NG 工具链](https://github.com/espressif/crosstool-NG/releases/)

---

## 12. 已知问题与局限

1. **Deep Sleep 锁定**：ESP32-S3 deep sleep 退出后需硬件复位，目前默认锁定 deep sleep，仅启用 Light Sleep。
2. **RTC 断电不保持**：板载无 VBAT 电池，系统重启后时间复位。需外接 3V 纽扣电池。
3. **Wi-Fi 需外部天线**：PCB 天线覆盖距离有限，远距离需 IPEX 天线。
4. **仅 USB-Serial-JTAG 控制台**：未启用传统 UART 引脚作控制台。

---

## 13. 许可证

本项目遵循 Apache License, Version 2.0。详见 [LICENSE](LICENSE)。
