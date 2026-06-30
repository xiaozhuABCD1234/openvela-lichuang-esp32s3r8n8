# nuttx 仓库依赖补丁说明

本文档记录 `vendor/openvela-esp` 板级移植所依赖的 `nuttx` 仓库修改。

其他开发者复现本移植时，需先在 `nuttx` 仓库应用以下补丁。


## 补丁列表

### 1. GCC 16 编译修复（必须）

**文件**：`include/nuttx/net/usrsock.h`

**问题**：GCC 16.1.0 将 `implicit-function-declaration` 视为错误。`usrsock.h` 中的 `usrsock_sem_timedwait()` 调用了 `net_sem_timedwait2()`，但后者声明在 `nuttx/net/net.h` 中且被 `#ifdef CONFIG_NET` 保护。当 `CONFIG_NET` 未启用时，编译报错。

**修复**：给 `usrsock_sem_timedwait()` 加 `#ifdef CONFIG_NET` 保护。

```diff
--- a/include/nuttx/net/usrsock.h
+++ b/include/nuttx/net/usrsock.h
@@ -316,11 +316,13 @@
  *
  ****************************************************************************/

+#ifdef CONFIG_NET
 static inline_function int
 usrsock_sem_timedwait(FAR sem_t *sem, bool interruptible,
                       unsigned int timeout)
 {
   return net_sem_timedwait2(sem, interruptible, timeout, &g_usrsock_lock,
                             NULL);
 }
+#endif
```

**影响范围**：仅当 `CONFIG_NET` 未启用时生效，不影响网络功能。

---

### 2. ESP32-P4 HAL 适配（ESP32-P4 板级需要）

**目录**：`arch/risc-v/src/common/espressif/`

**说明**：ESP32-P4 (RISC-V) 芯片 HAL 层驱动适配，包括：

| 模块    | 文件                                                    | 说明                 |
| ------- | ------------------------------------------------------- | -------------------- |
| 中断    | `esp_irq.c/h`                                           | 中断控制器驱动       |
| GPIO    | `esp_gpio.c/h`                                          | GPIO 驱动            |
| DMA     | `esp_dma.c/h`                                           | DMA 传输驱动         |
| SPI     | `esp_spi.c/h`, `esp_spi_slave.c`                        | SPI 主/从驱动        |
| I2C     | `esp_i2c.c/h`, `esp_i2c_bitbang.c/h`                    | I2C 驱动             |
| UART    | `esp_lowputc.c/h`, `esp_serial.c`                       | 串口驱动             |
| 定时器  | `esp_timer.c/h`, `esp_hr_timer.c/h`, `esp_tickless.c/h` | 定时器驱动           |
| PWM     | `esp_ledc.c/h`, `esp_mcpwm.c/h`                         | PWM 驱动             |
| Flash   | `esp_spiflash.c/h`, `esp_spiflash_mtd.c/h`              | SPI Flash 驱动       |
| Wi-Fi   | `esp_wifi_init.c`, `esp_wifi_utils.c/h`, `esp_wlan.c/h` | Wi-Fi 驱动           |
| RTC     | `esp_rtc.c/h`, `esp_rtc_gpio.c/h`                       | RTC 驱动             |
| 启动    | `esp_start.c/h`, `esp_vectors.S`                        | 启动代码             |
| 堆管理  | `esp_allocateheap.c`                                    | 堆初始化             |
| 看门狗  | `esp_wdt.c/h`                                           | WDT 驱动             |
| 其他    | `esp_idle.c`, `esp_systemreset.c/h`, `esp_random.c` 等  | 系统功能             |
| Kconfig | `Kconfig`                                               | 配置选项（+3561 行） |

**如果只移植 ESP32-S3**：可跳过此补丁，ESP32-S3 使用 `arch/xtensa/` 路径。

---

### 3. ESP32-S3 构建配置（ESP32-S3 板级需要）

**文件**：
- `arch/xtensa/src/esp32s3/Make.defs`
- `arch/xtensa/src/esp32s3/esp32s3_wifi_utils.c`

**说明**：ESP32-S3 (Xtensa) 构建规则调整，确保 Wi-Fi 驱动正确编译。

---

### 4. espressif 构建脚本

**文件**：`tools/espressif/Config.mk`

**说明**：Espressif 芯片通用构建配置调整。


## 应用方法

### 方法一：git diff 生成补丁

```bash
# 在 nuttx 仓库目录下
cd /path/to/openvela/nuttx

# 生成完整补丁
git diff > vendor/openvela-esp/doc/nuttx-changes.patch

# 其他开发者应用补丁
cd /path/to/openvela/nuttx
git apply vendor/openvela-esp/doc/nuttx-changes.patch
```

### 方法二：cherry-pick 提交

```bash
# 在 nuttx 仓库提交修改
cd /path/to/openvela/nuttx
git add -A
git commit -m "esp32: HAL adaptation for openvela-esp board port"

# 其他开发者 cherry-pick
git cherry-pick <commit-hash>
```

### 方法三：只应用 usrsock.h 修复（最小方案）

如果只想解决 GCC 16 编译问题，不移植 ESP32-P4：

```bash
# 只修改一个文件
cd /path/to/openvela/nuttx
git diff include/nuttx/net/usrsock.h | git apply
```


## 注意事项

1. **nuttx 仓库版本**：本移植基于 openvela 的 nuttx 分支，上游可能已合并部分修改
2. **GCC 16 兼容性**：`usrsock.h` 修复是通用问题，建议提交上游
3. **ESP32-P4 HAL**：大量修改，建议单独分支管理
4. **编译参数绕过**：如不修改 nuttx 源码，可添加 `-e -Wno-implicit-function-declaration` 绕过 GCC 16 错误（不推荐）
