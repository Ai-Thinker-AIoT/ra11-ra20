# Ping-Pong 示例（STM32F103CBT6 + LR20xx / LR11xx）—— 中文说明

本文档为英文版说明的中文翻译与补充，方便中文用户快速上手。

## 项目简介

本示例演示了在 STM32F103CBT6 开发板上，使用 Semtech Radio Access Controller (RAC) 驱动 LR2021 或 LR1121 射频芯片实现 LoRa 双向 Ping-Pong 通信。

- 一块板子作为 **Manager（主控端）**（默认启动后立即发送 PING）
- 另一块板子作为 **Subordinate（从属端）**（仅监听并回复 PONG）
- Manager 每成功完成一轮通信后计数器自增

---

## 1. 编译环境搭建（详细步骤）

### 1.1 克隆仓库

```bash
git clone <你的仓库地址> Ra-20_Ra-11
cd Ra-20_Ra-11
git submodule update --init --recursive   # 如果仓库包含子模块
```

### 1.2 安装编译工具链（以 Ubuntu / Debian / WSL2 为例）

```bash
sudo apt update

# 1. ARM 交叉编译工具链（推荐 10.x 或 12.x）
sudo apt install -y gcc-arm-none-eabi binutils-arm-none-eabi gdb-multiarch

# 2. 构建系统
sudo apt install -y cmake ninja-build

# 3. ST-Link 烧录与调试工具
sudo apt install -y stlink-tools

# 4. Python3 + pyserial（用于 debug.py 串口监视和烧录辅助脚本）
sudo apt install -y python3 python3-pip
pip3 install --user pyserial

# 5. Git（通常已预装）
sudo apt install -y git
```

**验证安装是否成功**：

```bash
arm-none-eabi-gcc --version
cmake --version          # 要求 ≥ 3.16
ninja --version
st-info --version
python3 -c "import serial; print('pyserial OK')"
```

### 1.3 设置环境变量（可选）

如果 `arm-none-eabi-gcc` 不在默认 PATH 中，请导出工具链目录：

```bash
export ARM_GNU_BIN=/usr/bin
# 或
export ARM_GNU_BIN=/opt/gcc-arm-none-eabi-10/bin
```

建议将上述命令加入 `~/.bashrc` 或 `~/.zshrc`。

---

## 2. 编译指令

### 推荐编译命令（LR1121 + Legacy EVK 引脚定义）

```bash
rm -Rf build/ ; \
cmake -L -S examples \
      -B build \
      -DCMAKE_BUILD_TYPE=MinSizeRel \
      -DLEGACY_EVK_LR20XX=true \
      -DBOARD=STM32F103CB \
      -DRAC_RADIO=lr1121 \
      -G Ninja ; \
cmake --build build --target ping_pong
```

### 常用变体

| 射频芯片   | 编译参数示例                                              | 说明                     |
|------------|-----------------------------------------------------------|--------------------------|
| LR2021     | `-DRAC_RADIO=lr2021 -DLEGACY_EVK_LR20XX=true`            | 老版 EVK 引脚定义        |
| LR1121     | `-DRAC_RADIO=lr1121`                                      | 标准 LR11xx 引脚         |
| LR1120     | `-DRAC_RADIO=lr1120`                                      | —                        |
| NUCLEO_L476| `-DBOARD=NUCLEO_L476 ...`                                 | 使用 L4 HAL              |

编译成功后在 `build/` 目录下会生成：
- `ping_pong.elf`
- `ping_pong.hex`
- `ping_pong.bin`

---

## 3. 硬件接线（STM32F103CBT6）

### 公共引脚（LR2021 / LR1121 通用）

| STM32F103CBT6 引脚 | 射频芯片引脚     | 功能             | 备注                  |
|--------------------|------------------|------------------|-----------------------|
| PA4                | NSS / CS         | SPI 片选         | —                     |
| PA5                | SCK              | SPI 时钟         | —                     |
| PA6                | MISO             | SPI MISO         | —                     |
| PA7                | MOSI             | SPI MOSI         | —                     |
| PB14               | NRST             | 射频复位         | 低电平有效            |
| PB1                | DIO1 / DIOX      | 射频中断         | 上升沿触发            |
| PA0                | BUSY             | 射频忙信号       | LR11xx / LR20xx       |
| PA8                | —                | LED_TX           | 发送时亮              |
| PB15               | —                | LED_RX           | 接收时亮              |
| PA9                | UART_TX          | 调试串口         | 115200 8N1            |
| PA10               | UART_RX          | 调试串口         | —                     |

### LR2021 / LR20xx（Legacy EVK 模式）
- 编译时需加 `-DLEGACY_EVK_LR20XX=true`
- DIOX 固定使用 PB1

### LR1121 / LR11xx
- 核心 SPI 与控制引脚与上面相同
- 天线切换与 LNA 控制由驱动自动处理

**电源建议**：MCU 与射频共用 3.3V 电源，靠近每个 VDD 引脚放置 100nF + 10µF 去耦电容。

---

## 4. 烧录固件

### 使用 debug.py（推荐）

```bash
./debug.py -s flash -b build/ping_pong.bin --stlink-port 0 --sudo
```

### 使用 st-flash

```bash
st-flash --serial <ST-LINK序列号> --reset write build/ping_pong.bin 0x08000000
```

### 使用 STM32_Programmer_CLI

```bash
STM32_Programmer_CLI -c port=SWD sn=<ST-LINK序列号> -w build/ping_pong.bin 0x08000000 -v -rst
```

---

## 5. 运行与验证

### 双板配置
- **Manager（主控端）**：默认行为，启动后立即发送 PING
  ```bash
  cmake ... -DPING_PONG_START_AS_SUBORDINATE=0   # 默认
  ```
- **Subordinate（从属端）**：仅监听，收到 PING 后回复 PONG
  ```bash
  cmake ... -DPING_PONG_START_AS_SUBORDINATE=1
  ```

### 正常运行日志（Manager 端）

成功运行后应持续看到以下日志（计数器不断递增）：

```
INFO: smtc_rac_init
INFO: USP/RAC Version: 1.0.0 
...
INFO: starting ping-pong as manager
INFO: sending (value=0, delay=0ms)
INFO: usp/rac: transaction is starting
INFO: usp/rac: new event: transaction (transmission) has ended (success)
INFO: receiving...
INFO: usp/rac: transaction is starting
INFO: usp/rac: new event: transaction (reception) has ended (success)
INFO: payload is correct, continuing
INFO: sending (value=1, delay=250ms)
...
```

- TX/RX LED 每轮通信闪烁一次
- 每 250ms 完成一次往返
- 不会出现重复的 `smtc_rac_init` 或看门狗复位

### 串口监视命令

```bash
./debug.py -s monitor -p /dev/ttyUSB0 --baud 115200
```

---

## 6. 常见问题排查

- **反复出现 `smtc_rac_init` / 看门狗复位**：通常是 DIO 引脚在回调注册前就配置了中断，或主循环中存在 1000ms 长延时导致 radio_planner 无法及时处理。本仓库已修复上述问题。
- **TX done 回调不触发**：请确认 `ping_pong` target **未定义** `ENABLE_PERIODIC_UPLINK`（该宏会与 ping-pong 事务冲突）。
- **射频类型不匹配**：编译参数必须与实际芯片一致（`-DRAC_RADIO=lr2021` 或 `lr1121`）。

---

# Ping-Pong Example (STM32F103CBT6 + LR20xx / LR11xx)

This example demonstrates bidirectional ping-pong communication over LoRa using the Semtech Radio Access Controller (RAC) on an STM32F103CBT6 board with LR2021 or LR1121 radio.

One board acts as **manager** (default, sends first PING on boot) and the other as **subordinate** (listens and replies with PONG). The manager increments a counter on every successful round-trip.

## 1. Build Environment Setup

### 1.1 Clone the Repository (if not already done)
```bash
git clone <your-repo-url> Ra-20_Ra-11
cd Ra-20_Ra-11
# If the repo uses submodules:
git submodule update --init --recursive
```

### 1.2 Install Required Tools

#### On Ubuntu / Debian / WSL2 (Recommended)

```bash
sudo apt update

# 1. ARM GCC Cross-Compiler Toolchain (10.x or 12.x recommended)
sudo apt install -y gcc-arm-none-eabi binutils-arm-none-eabi gdb-multiarch

# 2. Build system
sudo apt install -y cmake ninja-build

# 3. ST-Link tools for flashing and debugging
sudo apt install -y stlink-tools

# 4. Python3 + pyserial (required by debug.py for serial monitor & flashing helper)
sudo apt install -y python3 python3-pip
pip3 install --user pyserial

# 5. Git (usually pre-installed)
sudo apt install -y git
```

#### On Windows (Native)

1. Download and install **ARM GNU Toolchain** from the official ARM website.
2. Install **CMake** and add it to PATH.
3. Install **Ninja** (or use Visual Studio / MinGW Makefiles).
4. Install **ST-Link USB drivers** and **STM32CubeProgrammer** (or use `stlink` package via MSYS2/MinGW).
5. Install **Python 3** + `pip install pyserial`.

#### On macOS

```bash
brew install cmake ninja
brew install --cask gcc-arm-embedded   # or use official ARM package
brew install stlink
pip3 install pyserial
```

### 1.3 Verify the Installation

Run the following commands to confirm everything is correctly installed:

```bash
arm-none-eabi-gcc --version          # Should print "arm-none-eabi-gcc (GNU Arm Embedded Toolchain ...)"
cmake --version                      # ≥ 3.16
ninja --version
st-info --version                    # or STM32_Programmer_CLI --version
python3 -c "import serial; print(serial.__version__)"
```

### 1.4 Environment Variables (Optional but Recommended)

If `arm-none-eabi-gcc` is not in your default `PATH`, export the directory containing the toolchain:

```bash
export ARM_GNU_BIN=/usr/bin          # Typical location on Ubuntu/WSL
# or
export ARM_GNU_BIN=/opt/gcc-arm-none-eabi-10/bin
```

You can add the line above to your `~/.bashrc` or `~/.zshrc` so it persists across terminals.

### 1.5 Recommended Directory Layout
```text
~/project/stm32_project/semtech_chip_driver/Ra-20_Ra-11/
├── examples/               # CMake entry point (contains this readme)
├── smtc_rac_lib/
├── examples/smtc_hal_f1/   # F103-specific HAL implementation
├── build/                  # Generated by CMake (safe to delete)
└── ...
```

After completing the steps above you are ready to build the firmware (see section 2).

## 2. Build Instructions

Clean + configure + build (example for LR1121 on legacy-style LR20xx EVK pinout):

```bash
rm -Rf build/ ; \
cmake -L -S examples \
      -B build \
      -DCMAKE_BUILD_TYPE=MinSizeRel \
      -DLEGACY_EVK_LR20XX=true \
      -DBOARD=STM32F103CB \
      -DRAC_RADIO=lr1121 \
      -G Ninja ; \
cmake --build build --target ping_pong
```

### Common Variations
| Radio       | Command snippet                                      | Notes |
|-------------|------------------------------------------------------|-------|
| LR2021      | `-DRAC_RADIO=lr2021 -DLEGACY_EVK_LR20XX=true`       | Legacy EVK pinout (DIOX on PB1) |
| LR1121      | `-DRAC_RADIO=lr1121`                                | Standard LR11xx pinout |
| LR1120      | `-DRAC_RADIO=lr1120`                                | — |
| NUCLEO_L476 | `-DBOARD=NUCLEO_L476 ...`                           | L4 HAL |

After successful build you will find:
- `build/ping_pong.elf`
- `build/ping_pong.hex`
- `build/ping_pong.bin`

## 3. Hardware Wiring (STM32F103CBT6)

### Common Pins (all radios)
| STM32F103CBT6 | Radio Pin     | Function          | Notes |
|---------------|---------------|-------------------|-------|
| PA4           | NSS / CS      | SPI Chip Select   | — |
| PA5           | SCK           | SPI Clock         | — |
| PA6           | MISO          | SPI MISO          | — |
| PA7           | MOSI          | SPI MOSI          | — |
| PB14          | NRST          | Radio Reset       | Active low |
| PB1           | DIO1 / DIOX   | Radio IRQ         | Rising edge |
| PA0           | BUSY          | Radio Busy        | LR11xx / LR20xx |
| PA8           | —             | LED_TX            | On during TX |
| PB15          | —             | LED_RX            | On during RX |
| PA9           | UART_TX       | Debug UART        | 115200 8N1 |
| PA10          | UART_RX       | Debug UART        | — |

### LR2021 / LR20xx Specific (Legacy EVK)
- `LEGACY_EVK_LR20XX=true` selects the pinout used on older LR20xx EVKs.
- Antenna switch / RF control pins are handled internally by the driver when this flag is set.
- DIOX is forced to PB1.

### LR1121 / LR11xx Specific
- Same core SPI + control pins as above.
- Additional LNA control (PB0) and antenna switch logic are enabled automatically when `RAC_RADIO=lr1121`.

**Power**:
- 3.3 V for both MCU and radio (shared or separate LDO recommended).
- Add 100 nF + 10 µF decoupling close to each VDD pin.

## 4. Flashing the Firmware

### Using debug.py (recommended)
```bash
./debug.py -s flash -b build/ping_pong.bin --stlink-port 0 --sudo
```

### Using st-flash directly
```bash
st-flash --serial <ST-LINK-SN> --reset write build/ping_pong.bin 0x08000000
```

### Using STM32_Programmer_CLI
```bash
STM32_Programmer_CLI -c port=SWD sn=<ST-LINK-SN> -w build/ping_pong.bin 0x08000000 -v -rst
```

## 5. Running & Verification

### Two-Board Setup
1. **Manager board** (default): sends the first PING on boot.
   ```bash
   cmake ... -DPING_PONG_START_AS_SUBORDINATE=0   # (default)
   ```

2. **Subordinate board**: only listens and replies with PONG.
   ```bash
   cmake ... -DPING_PONG_START_AS_SUBORDINATE=1
   ```

### Expected Serial Log (Manager side)
After both boards are powered, you should see continuous successful exchanges:

```
INFO: smtc_rac_init
INFO: USP/RAC Version: 1.0.0 
...
INFO: starting ping-pong as manager
INFO: sending (value=0, delay=0ms)
INFO: usp/rac: transaction is starting
INFO: usp/rac: new event: transaction (transmission) has ended (success)
INFO: receiving...
INFO: usp/rac: transaction is starting
INFO: usp/rac: new event: transaction (reception) has ended (success)
INFO: payload is correct, continuing
INFO: sending (value=1, delay=250ms)
...
```

- TX / RX LEDs blink on every transaction.
- Counter increments every ~250 ms round-trip.
- No repeated `smtc_rac_init` or watchdog resets.

### Using the Serial Monitor
```bash
./debug.py -s monitor -p /dev/ttyUSB0 --baud 115200
```

Type `help()` (if using axk_cmd_test) or simply observe the ping-pong log.

## 6. Configuration Options

| CMake / C define                        | Default | Description |
|-----------------------------------------|---------|-------------|
| `PING_PONG_START_AS_SUBORDINATE`        | 0       | 0 = manager, 1 = subordinate |
| `SUBORDINATE_PROCESSING_TIME_MS`        | 10      | Delay before subordinate replies |
| `RF_FREQ_IN_HZ` / `TX_OUTPUT_POWER_DBM` | —       | Defined in `app_ping_pong.h` |

## 7. Troubleshooting

- **Repeated `smtc_rac_init` / watchdog reset**: Usually caused by DIO pin being configured with IRQ before the callback is registered, or by a 1000 ms sleep in the main loop starving the radio planner. Both issues have been fixed in the current version.
- **No TX done callback**: Ensure `ENABLE_PERIODIC_UPLINK` is **not** defined for the `ping_pong` target (it conflicts with the ping-pong manager transaction).
- **Wrong radio type**: Match `-DRAC_RADIO=lr2021` (or lr1121) and the corresponding `-DLEGACY_EVK_LR20XX` flag.

## License

Clear BSD License – Copyright Semtech Corporation.

---

**Happy testing!** If you see the continuous “payload is correct, continuing” messages with incrementing counters, the ping-pong link is working correctly.