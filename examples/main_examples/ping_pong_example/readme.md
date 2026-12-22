# Ping-Pong 示例（STM32F103CBT6 + LR20xx / LR11xx）—— 中文说明

本文档为英文版说明的中文翻译与补充，方便中文用户快速上手。

> 面向 **Ra-11 / Ra-11H（LR1121）+ STM32F103C8T6** 的专用说明（含 C8T6 板型选择、
> 主从配置、成功日志和排查清单）见仓库根目录
> [`Ra-11_Ra-11H_application.md`](../../../Ra-11_Ra-11H_application.md)。

## 项目简介

本示例演示了在 STM32F103CBT6 开发板上，使用 Semtech Radio Access Controller (RAC) 驱动 LR2012 / LR2021 / LR2022（LR20xx）或 LR1121 射频芯片实现 LoRa 双向 Ping-Pong 通信。

- 一块板子作为 **master（主控端）**（默认启动后立即发送 252 字节 `0x55`）
- 另一块板子作为 **slave（从属端）**（仅监听，收到后回复 252 字节 `0x88`）
- master 每成功完成一轮通信后包序号自增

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

### 推荐编译命令（STM32F103CBT6 + LR2012，Legacy EVK 引脚定义）

```bash
rm -Rf build/ ; \
cmake -L -S examples \
      -B build \
      -DCMAKE_BUILD_TYPE=MinSizeRel \
      -DLEGACY_EVK_LR20XX=OFF \
      -DBOARD=STM32F103CB \
      -DRAC_RADIO=lr2012 \
      -G Ninja ; \
cmake --build build --target ping_pong
```

> LR2012 是 LR2021 的衍生型号，除 2.4 GHz HF 通路（引脚 31/32）不连接外，
> SPI 命令、寄存器与 LR2021 相同，因此编译时复用 LR2021 驱动。
> `-DRAC_RADIO=lr2012` 会被映射到 LR20xx 驱动族并定义 `LR2021` 宏；
> 也可以直接用 `-DRAC_RADIO=lr2021` 编译 LR2012。ping-pong 使用 868 MHz
> Sub-GHz 频段，不依赖 HF 通路。

### 常用变体

| 射频芯片   | 编译参数示例                                              | 说明                     |
|------------|-----------------------------------------------------------|--------------------------|
| LR2012     | `-DRAC_RADIO=lr2012 -DLEGACY_EVK_LR20XX=OFF`              | LR2012 EVK/XIAO，DIO8 中断 |
| LR2021     | `-DRAC_RADIO=lr2021 -DLEGACY_EVK_LR20XX=ON`               | 老版 EVK，DIO9 中断       |
| LR2022     | `-DRAC_RADIO=lr2022 -DLEGACY_EVK_LR20XX=ON`               | 与老版 EVK 引脚相同       |
| LR1121     | `-DRAC_RADIO=lr1121`                                      | 标准 LR11xx 引脚         |
| LR1120     | `-DRAC_RADIO=lr1120`                                      | —                        |
| NUCLEO_L476| `-DBOARD=NUCLEO_L476 ...`                                 | 使用 L4 HAL              |

编译成功后在 `build/` 目录下会生成：
- `ping_pong.elf`
- `ping_pong.hex`
- `ping_pong.bin`

---

## 3. 硬件接线（STM32F103CBT6）

### 公共引脚（LR2012 / LR2021 / LR2022 / LR1121 通用）

| STM32F103CBT6 引脚 | 射频芯片引脚     | 功能             | 备注                  |
|--------------------|------------------|------------------|-----------------------|
| PA4                | NSS / CS         | SPI 片选         | —                     |
| PA5                | SCK              | SPI 时钟         | —                     |
| PA6                | MISO             | SPI MISO         | —                     |
| PA7                | MOSI             | SPI MOSI         | —                     |
| PB14               | NRST             | 射频复位         | 低电平有效（与 F103C8T6 参考板一致） |
| PB1                | DIO1 / DIOX      | 射频中断         | 上升沿触发            |
| PA0                | BUSY             | 射频忙信号       | LR11xx / LR20xx       |
| PA8                | —                | LED_TX           | 发送时亮              |
| PB15               | —                | LED_RX           | 接收时亮              |
| PA9                | UART_TX          | 调试串口         | 115200 8N1            |
| PA10               | UART_RX          | 调试串口         | —                     |

### LR2012 / LR2021 / LR2022（Legacy EVK 模式）
- LR2012 EVK/XIAO 用 `-DLEGACY_EVK_LR20XX=OFF`（DIO8）；老版 LR2021 EVK 用 `ON`（DIO9）
- 固件同时把 DIO8/DIO9 配成 IRQ，接错 `LEGACY_EVK_LR20XX` 也能收到中断
- DIOX 固定使用 PB1
- **LR2012 与 LR2021 引脚完全一致**，仅 HF 通路（引脚 31/32）不连接；本示例只用 Sub-GHz，可直接按 LR2021 接线
- 上述引脚与 **STM32F103C8T6 驱动 LR2021** 的参考配置相同（C8T6 与 CBT6 同封装同引脚，仅 Flash 容量不同）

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

角色在编译时通过 `PING_PONG_START_AS_SLAVE` 指定，默认 `0`（master）。两块板必须分别编译并烧录不同角色的固件，建议使用不同构建目录。

lr2012芯片驱动固件编译方法：
- **master（主控端，默认）**：不传该参数，或显式传 `OFF/0`；启动后立即发送 252 字节 `0x55`
  ```bash
rm -rf build-lr2012-master && cmake -S examples -B build-lr2012-master -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel -DBOARD=STM32F103CB -DRAC_RADIO=lr2012 -DLEGACY_EVK_LR20XX=OFF && cmake --build build-lr2012-master --target ping_pong
  ```
- **slave（从属端）**：传 `ON/1`；仅监听，收到 master 的 252 字节 `0x55` 后回复 252 字节 `0x88`
  ```bash
rm -rf build-lr2012-slave && cmake -S examples -B build-lr2012-slave -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel -DBOARD=STM32F103CB -DRAC_RADIO=lr2012 -DLEGACY_EVK_LR20XX=OFF -DPING_PONG_START_AS_SLAVE=ON && cmake --build build-lr2012-slave --target ping_pong
  ```

lr2021芯片驱动固件编译方法：
- **master（主控端，默认）**：不传该参数，或显式传 `OFF/0`；启动后立即发送 252 字节 `0x55`
  ```bash
rm -rf build-lr2021-master && cmake -S examples -B build-lr2021-master -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel -DBOARD=STM32F103CB -DRAC_RADIO=lr2021 -DLEGACY_EVK_LR20XX=OFF && cmake --build build-lr2021-master --target ping_pong
  ```
- **slave（从属端）**：传 `ON/1`；仅监听，收到 master 的 252 字节 `0x55` 后回复 252 字节 `0x88`
  ```bash
rm -rf build-lr2021-slave && cmake -S examples -B build-lr2021-slave -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel -DBOARD=STM32F103CB -DRAC_RADIO=lr2021 -DLEGACY_EVK_LR20XX=OFF -DPING_PONG_START_AS_SLAVE=ON && cmake --build build-lr2021-slave --target ping_pong
  ```

使用 `build.sh` 时：

```bash
BUILD_DIR=build-master ./build.sh lr2012 ping_pong
BUILD_DIR=build-slave PING_PONG_START_AS_SLAVE=ON ./build.sh lr2012 ping_pong
```

`SLAVE_PROCESSING_TIME_MS` 可调整 slave 回复前的等待时间（默认 100 ms，应小于前导码搜索超时 255 个符号，SF9/125kHz 下约 1s）。修改角色或该参数后需要重新 configure，不能复用另一角色的构建目录。建议先给 slave 上电，再给 master 上电。

### 正常运行日志（master 端）

成功运行后应持续看到以下日志（包序号不断递增）：

```
INFO: compile time: Oct 27 2025 13:47:00
INFO: work mode: master
...
INFO: starting ping-pong as master
INFO: sending 252 bytes of 0x55 (delay=0ms)
INFO: TXDONE: packet #1 sent (252 bytes of 0x55)
INFO: receiving...
INFO: RXDONE: packet #1 received, size=252, RSSI=-42 dBm, SNR=9 dB
INFO: sending 252 bytes of 0x55 (delay=250ms)
...
```

- TX/RX LED 每轮通信闪烁一次
- 252 字节载荷在 SF9/125kHz 下约 1.3s，一次完整往返约 2.8s
- 不会出现看门狗复位

### 串口监视命令

```bash
./debug.py -s monitor -p /dev/ttyUSB0 --baud 115200
```

---

## 6. 常见问题排查

- **反复复位 / 看门狗复位**：通常是 DIO 引脚在回调注册前就配置了中断，或主循环中存在 1000ms 长延时导致 radio_planner 无法及时处理。本仓库已修复上述问题。
- **TX done 回调不触发**：先确认 DIOX（PB1）接到射频的 DIO8 或 DIO9（固件已同时把两者配为 IRQ）；并确认 `ping_pong` target **未定义** `ENABLE_PERIODIC_UPLINK`（该宏会与 ping-pong 事务冲突）。
- **串口停在第一次 `sending` / `receiving`，或反复打印 `RP: ERROR - delay`**：软件定时器时钟与 MCU 实际主频不一致。本仓库的 `hal_lp_timer` 已改为按 `PCLK1` 动态计算预分频；若自行改回 72 MHz，无需再改定时器代码。
- **射频类型不匹配**：编译参数必须与实际芯片一致（`-DRAC_RADIO=lr2012`、`lr2021` 或 `lr1121`）。

---

# Ping-Pong Example (STM32F103CBT6 + LR20xx / LR11xx)

This example demonstrates bidirectional ping-pong communication over LoRa using the Semtech Radio Access Controller (RAC) on an STM32F103CBT6 board with LR2012 / LR2021 / LR2022 (LR20xx) or LR1121 radio.

One board acts as **master** (default, sends 252 bytes of `0x55` on boot) and the other as **slave** (listens and replies with 252 bytes of `0x88`). The master increments the packet counter on every successful round-trip.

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

Clean + configure + build (STM32F103CBT6 + LR2012, legacy EVK pinout):

```bash
rm -Rf build/ ; \
cmake -L -S examples \
      -B build \
      -DCMAKE_BUILD_TYPE=MinSizeRel \
      -DLEGACY_EVK_LR20XX=OFF \
      -DBOARD=STM32F103CB \
      -DRAC_RADIO=lr2012 \
      -G Ninja ; \
cmake --build build --target ping_pong
```

> LR2012 is an LR2021 derivative: pins 31/32 (the 2.4 GHz HF path) are not
> connected, while SPI commands and registers are identical. The LR2012 build
> therefore reuses the LR2021 driver and defines `LR2021`. You may also pass
> `-DRAC_RADIO=lr2021`; ping-pong uses the 868 MHz Sub-GHz band and does not
> need the HF path.

### Common Variations
| Radio       | Command snippet                                      | Notes |
|-------------|------------------------------------------------------|-------|
| LR2012      | `-DRAC_RADIO=lr2012 -DLEGACY_EVK_LR20XX=OFF`        | LR2012 EVK/XIAO, DIO8 IRQ |
| LR2021      | `-DRAC_RADIO=lr2021 -DLEGACY_EVK_LR20XX=ON`         | Legacy EVK, DIO9 IRQ |
| LR2022      | `-DRAC_RADIO=lr2022 -DLEGACY_EVK_LR20XX=ON`         | Legacy EVK pinout |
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
| PB14          | NRST          | Radio Reset       | Active low (matches F103C8T6 reference) |
| PB1           | DIO1 / DIOX   | Radio IRQ         | Rising edge |
| PA0           | BUSY          | Radio Busy        | LR11xx / LR20xx |
| PA8           | —             | LED_TX            | On during TX |
| PB15          | —             | LED_RX            | On during RX |
| PA9           | UART_TX       | Debug UART        | 115200 8N1 |
| PA10          | UART_RX       | Debug UART        | — |

### LR2012 / LR2021 / LR2022 Specific (Legacy EVK)
- `LEGACY_EVK_LR20XX=ON` selects DIO9 (older LR2021 shield); `OFF` selects DIO8 (LR2012 EVK/XIAO).
- The BSP now configures **both DIO8 and DIO9** as IRQ outputs, so a wrong `LEGACY_EVK_LR20XX` value no longer results in a missing TX-done/RX-done interrupt.
- DIOX is forced to PB1.
- **LR2012 has the same pinout as LR2021**; only the HF path (pins 31/32) is not connected. Ping-pong uses Sub-GHz, so LR2021 wiring applies unchanged.
- These pins match the proven **STM32F103C8T6 + LR2021** reference (C8T6 and CBT6 share the same package/pinout; only Flash size differs).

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

The role is selected at build time with `PING_PONG_START_AS_SLAVE` (default `0` = master). Build and flash a separate firmware for each board; use different build directories.

1. **Master board** (default): omit the option, or pass `OFF/0`. Sends 252 bytes of `0x55` on boot.
   ```bash
   cmake -S examples -B build-master -G Ninja \
     -DCMAKE_BUILD_TYPE=MinSizeRel \
     -DBOARD=STM32F103CB -DRAC_RADIO=lr2012 -DLEGACY_EVK_LR20XX=OFF
   cmake --build build-master --target ping_pong
   ```

2. **Slave board**: pass `ON/1`. Only listens and replies with 252 bytes of `0x88`.
   ```bash
   cmake -S examples -B build-slave -G Ninja \
     -DCMAKE_BUILD_TYPE=MinSizeRel \
     -DBOARD=STM32F103CB -DRAC_RADIO=lr2012 -DLEGACY_EVK_LR20XX=OFF \
     -DPING_PONG_START_AS_SLAVE=ON
   cmake --build build-slave --target ping_pong
   ```

With `build.sh`:

```bash
BUILD_DIR=build-master ./build.sh lr2012 ping_pong
BUILD_DIR=build-slave PING_PONG_START_AS_SLAVE=ON ./build.sh lr2012 ping_pong
```

`SLAVE_PROCESSING_TIME_MS` sets the delay before the slave replies (default 100 ms; keep it below the 255-symbol preamble timeout, about 1 s at SF9/125 kHz). Reconfigure after changing the role or this delay; do not reuse the other role's build directory. Power the slave first, then the master.

### Expected Serial Log (Master side)
After both boards are powered, you should see continuous successful exchanges:

```
INFO: compile time: Oct 27 2025 13:47:00
INFO: work mode: master
...
INFO: starting ping-pong as master
INFO: sending 252 bytes of 0x55 (delay=0ms)
INFO: TXDONE: packet #1 sent (252 bytes of 0x55)
INFO: receiving...
INFO: RXDONE: packet #1 received, size=252, RSSI=-42 dBm, SNR=9 dB
INFO: sending 252 bytes of 0x55 (delay=250ms)
...
```

- TX / RX LEDs blink on every transaction.
- A 252-byte payload takes about 1.3 s at SF9/125 kHz, so one round-trip takes about 2.8 s.
- No watchdog resets.

### Using the Serial Monitor
```bash
./debug.py -s monitor -p /dev/ttyUSB0 --baud 115200
```

Type `help()` (if using axk_cmd_test) or simply observe the ping-pong log.

## 6. Configuration Options

| CMake / C define                        | Default | Description |
|-----------------------------------------|---------|-------------|
| `PING_PONG_START_AS_SLAVE`              | 0       | 0 = master, 1 = slave |
| `SLAVE_PROCESSING_TIME_MS`              | 100     | Delay before the slave replies |
| `RF_FREQ_IN_HZ` / `TX_OUTPUT_POWER_DBM` | —       | Defined in `main_ping_pong.h` |

## 7. Troubleshooting

- **Repeated resets / watchdog reset**: Usually caused by DIO pin being configured with IRQ before the callback is registered, or by a 1000 ms sleep in the main loop starving the radio planner. Both issues have been fixed in the current version.
- **No TX done callback**: Check that DIOX (PB1) is wired to the radio's DIO8 or DIO9 (both are configured as IRQ now), and ensure `ENABLE_PERIODIC_UPLINK` is **not** defined for the `ping_pong` target.
- **Stuck after the first `sending`/`receiving`, or repeated `RP: ERROR - delay`**: software timer clock does not match the MCU clock. `hal_lp_timer` now derives its prescaler from `PCLK1`; this also keeps working if 72 MHz is restored later.
- **Wrong radio type**: Match `-DRAC_RADIO=lr2012` (or `lr2021`/`lr1121`) and the corresponding `-DLEGACY_EVK_LR20XX` flag.

## License

Clear BSD License – Copyright Semtech Corporation.

---

**Happy testing!** If you see continuous `TXDONE` / `RXDONE` messages with incrementing packet numbers, the ping-pong link is working correctly.