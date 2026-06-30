# lichuang-esp32s3r8n8 — openvela Board Port

## 开发板简介

lichuang-esp32s3r8n8 是立创(LCSC)推出的 ESP32-S3R8N8 核心板/开发板。

### 硬件规格

| 项目  | 参数                       |
| ----- | -------------------------- |
| SoC   | ESP32-S3 (Xtensa LX7 双核) |
| Flash | 16MB (Quad SPI)            |
| PSRAM | 8MB (Octal SPI)            |
| USB   | USB Serial/JTAG (内置)     |
| LED   | GPIO48 (用户 LED)          |
| GPIO  | 引出 24 个可用 IO          |

## 构建方法

### 前提条件

#### 工具链

| 架构 | 推荐工具链 | 版本 | 说明 |
|------|-----------|------|------|
| Xtensa (ESP32-S3) | `xtensa-esp-elf-gcc` (Espressif 官方) | 16.1.0 | 从 [espressif/crosstool-NG](https://github.com/espressif/crosstool-NG) 下载 `xtensa-esp-elf-16.1.0_20260609-x86_64-linux-gnu.tar.xz` |
| RISC-V (ESP32-P4) | `riscv32-esp-elf-gcc` (Espressif 官方) | 16.1.0 | 从 [espressif/crosstool-NG](https://github.com/espressif/crosstool-NG) 下载 `riscv32-esp-elf-16.1.0_20260609-x86_64-linux-gnu.tar.xz` |

工具链也可使用 openvela 预编译目录中的版本（`prebuilts/gcc/linux-x86_64/`），但版本较旧（GCC 12.2.0 / 13.4.0）。

> **注意**：GCC 16 默认将 `implicit-function-declaration` 视为错误。如遇编译错误，可添加 `-e -Wno-implicit-function-declaration` 参数。

```bash
# ESP32-S3 (Xtensa)
export PATH="/path/to/openvela/prebuilts/gcc/linux-x86_64/xtensa-esp-elf/bin:$PATH"

# ESP32-P4 (RISC-V)
export PATH="/path/to/openvela/prebuilts/gcc/linux-x86_64/riscv32-esp-elf/bin:$PATH"
```

2. **esptool**: Python 虚拟环境中安装（`source myenv/bin/activate`）

```bash
source /path/to/openvela/myenv/bin/activate
```

### 三种配置

> **注意**：本板现位于统一仓库 `vendor/openvela-esp/` 下。构建命令使用完整路径格式。

| 配置     | 构建命令                                   | 用途                                                        |
| -------- | ------------------------------------------ | ----------------------------------------------------------- |
| **nsh**  | `./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/nsh/ -j8`  | 最小 NSH shell 系统，用于串口调试                           |
| **test** | `./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/test/ -j8` | 全功能验证配置：OSTest + LittleFS + Timer + PWM + SHM + RTC + PM (Light Sleep) |
| **wifi** | `./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/wifi/ -j8` | Station 模式 Wi-Fi + TCP/IP + DHCP + ping + PM (Light Sleep) |

构建时若使用 GCC 16 新工具链，需添加 `-e -Wno-implicit-function-declaration`：
```bash
./build.sh vendor/openvela-esp/boards/esp32s3/lichuang-esp32s3r8n8/configs/nsh/ \
  -e -Wno-implicit-function-declaration -j8
```

### 烧录方法

```bash
esptool.py -c esp32s3 -p /dev/ttyACM0 -b 460800 write_flash 0x0 nuttx.bin
```

也可使用 ESP32 的 USB DFU 或串口烧录。

### 串口连接

板载 USB 口提供 USB-Serial-JTAG 控制器，连接后出现 `/dev/ttyACM0`：

```bash
screen /dev/ttyACM0 115200
```

系统启动后自动进入 NSH Shell。

## 目录结构

本板位于统一仓库 `vendor/openvela-esp/` 下，该仓库同时包含两块开发板：

```
vendor/openvela-esp/
├── Kconfig                          # 顶层 Kconfig（openvela-esp Programs）
├── Make.defs
├── Makefile
├── boards/
│   ├── esp32s3/lichuang-esp32s3r8n8/    # ← 本板
│   │   ├── Kconfig                  # 板级 Kconfig（MTD分区、FS选择、PM配置）
│   │   ├── include/
│   │   │   └── board.h              # 时钟、LED、GPIO 定义
│   │   ├── scripts/
│   │   │   └── Make.defs            # 链接脚本配置
│   │   ├── src/
│   │   │   ├── Make.defs            # 源文件编译规则
│   │   │   ├── esp32s3_appinit.c    # 应用初始化
│   │   │   ├── esp32s3_boot.c       # 板级启动入口
│   │   │   ├── esp32s3_bringup.c    # 驱动初始化（Timer/I2C/WiFi/GPIO/PWM/SPIFLASH）
│   │   │   ├── esp32s3_gpio.c       # GPIO 驱动（24个IO，含LED）
│   │   │   ├── esp32s3_ledc.c       # PWM (LEDC) 驱动
│   │   │   ├── esp32s3_reset.c      # 系统复位
│   │   │   └── lichuang-esp32s3r8n8.h # 板级头文件
│   │   └── configs/
│   │       ├── nsh/defconfig        # 最小 NSH 配置
│   │       ├── test/defconfig       # 全功能验证配置
│   │       └── wifi/defconfig       # Wi-Fi 配置
│   └── esp32p4/waveshare-esp32p4-wifi6/  # 另一块板 (ESP32-P4)
│       ├── Kconfig, include/, configs/, scripts/, src/
└── chips/
    └── esp32p4/                     # ESP32-P4 芯片层 HAL
        ├── Kconfig, Make.defs, chip.h, include/, scripts/
```

## 各阶段验证方法

### 阶段一：系统启动与基础驱动

构建 nsh 或 test 配置，烧录后串口应看到 NSH 提示符：

```
NuttShell (NSH) NuttX-12.x.x.x
nsh>
```

在 NSH 中验证：

```bash
# 测试 GPIO (LED)
nsh> gpio export 48 out
nsh> gpio set 48 1    # LED 亮
nsh> gpio set 48 0    # LED 灭

# 查看系统信息
nsh> cat /proc/uptime
nsh> cat /proc/version
nsh> cat /proc/cpuinfo
```

### 阶段二：核心子系统验证

#### 多任务调度 + IPC (test 配置)

```bash
nsh> ostest
```

`ostest` 自动运行以下测试：
- 多优先级任务创建/删除
- FIFO 调度策略
- Round-Robin 调度（素数搜索，可配置范围）
- 信号量（普通/命名/超时）
- 消息队列（普通/超时）
- 条件变量（普通/超时）
- 屏障同步 (barrier)
- 调度锁测试

#### 文件系统 (test 配置)

SPIFLASH 自动初始化为 LittleFS 并挂载。NSH 中验证：

```bash
nsh> mount
nsh> echo "Hello openvela" > /mnt/spiflash/test.txt
nsh> cat /mnt/spiflash/test.txt
nsh> ls /mnt/spiflash/
```

#### 定时器精度测试 (test 配置)

```bash
nsh> timer
```

默认配置：/dev/timer0，1秒间隔，20个样本。

#### 共享内存 IPC (test 配置)

```bash
nsh> shm_test
```

### 阶段三：扩展能力

#### Wi-Fi 通信 (wifi 配置)

```bash
# 扫描 Wi-Fi
nsh> wapi wlan0 scan

# 连接 AP
nsh> wapi wlan0 connect "SSID" "password"

# 获取 IP
nsh> dhclient wlan0

# Ping 测试
nsh> ping 8.8.8.8
```

#### PWM 控制 (test 配置)

```bash
# 设置 PWM 频率和占空比
nsh> pwm -p /dev/pwm0 -f 1000 -d 500
```

#### RTC 实时时钟 (test 配置)

```bash
# 设置系统时间（格式：MMM DD HH:MM:SS YYYY）
nsh> date -s "Jun 30 12:00:00 2026"

# 查看当前时间
nsh> date

# RTC 设备节点
nsh> ls /dev/rtc*
```

> **注意**：ESP32-S3 RTC 备份域需 VBAT 引脚外接电池才能断电保持时间。板载无 VBAT 电池时，系统重启后时间会复位。

#### PM 电源管理 (test / wifi 配置)

启用 `CONFIG_PM` 后，系统 idle 时会自动进入 **Light Sleep**（轻度睡眠，PM_STANDBY），CPU 时钟关闭，RAM 保持。PM框架默认使用 Greedy Governor，系统空闲 10 秒后允许进入 Light Sleep。

```bash
# 查看 PM 状态
nsh> cat /proc/pm/state0
nsh> cat /proc/pm/wakelock0
```

系统启动日志可见 PM 初始化信息：
```
PM: deep sleep locked, light sleep enabled
```

> **注意**：Deep Sleep（PM_SLEEP）被锁定以防止无意进入，因为 ESP32-S3 deep sleep 退出后需硬件复位才能恢复。Light Sleep 完全可用，RAM 保持，支持 RTC 定时器、WiFi、GPIO 唤醒。

## 测试结果

详见 `docs/test-report.md`。

## 已知问题

1. **nsh 配置不含定时器驱动**：nsh 为最小配置，未启用 `CONFIG_ESP32S3_TIMER0`。如需定时器请在 test 或自定义配置中使用。
2. **SPIFLASH 自动挂载**：SPIFLASH MTD 分区在 bringup 中初始化为 LittleFS 并自动挂载。
3. **Wi-Fi 需外部天线**：ESP32-S3 使用板载 PCB 天线或 IPEX 天线。
4. **仅 USB 串口**：控制台通过 USB Serial/JTAG，非 UART 引脚。
5. **RTC 断电保持需 VBAT 电池**：RTC 驱动功能完整（可设时间、走时准确），但重启后时间复位是硬件无 VBAT 电池所致。如接 3V 纽扣电池到 VBAT 引脚，断电能保持。
