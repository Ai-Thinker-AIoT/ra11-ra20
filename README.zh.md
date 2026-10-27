[![English](https://img.shields.io/badge/English-README-green)](README.md)

# 统一软件平台（USP）

> USP v1.0.0

本仓库面向安信可 Ra-11/Ra-20 模组开发，包含 Semtech Unified Software Platform（USP）、Radio Access Component（RAC）、Radio Planner、RAL/RALF、LR11xx/LR20xx/SX126x 驱动、LoRa Basics Modem 4.9.0、STM32 示例和 Zephyr 模块描述。

## 支持范围

- MCU：STM32F103CB、NUCLEO-L476、NUCLEO-L073（不同组合的验证程度不同）。
- 射频芯片：LR1110、LR1120、LR1121、LR2012、LR2021、LR2022、SX1261、SX1262、SX1268。
- 示例：ping-pong、周期上行、RTToF、PER、FSK/FLRC、LR-FHSS、频谱扫描、多协议、LCTT、连续波、CAD、硬件 Modem 等。
- 根许可证为 Clear BSD；第三方组件条款见 `LICENSES.txt`，各子组件的许可证文件仍然有效。

“可构建”不等于完成硬件验证。不同射频前端、晶振、PA、天线、区域频段和固件版本需要各自验证。

## 推荐构建路径

安装 CMake 3.25 或更高版本、Ninja 和 ARM GNU Toolchain，然后在 Linux/WSL 中执行：

```bash
chmod +x build.sh
./build.sh lr2012 ping_pong   # STM32F103CBT6 + LR2012（Ra-20）
./build.sh lr1121 ping_pong   # STM32F103CBT6 + LR1121（Ra-11）
```

上述命令使用 `STM32F103CB` 板型，输出写入 `build-local/`。仓库中已提交的 `build/` 是历史产物，包含原开发机的 CMake 缓存路径，不应作为新环境的构建目录。

其他示例：

```bash
./build.sh examples-list
BOARD=NUCLEO_L476 ./build.sh lr2021 periodical_uplink
```

如 CMake 不在 `PATH`，可设置 `CMAKE_BIN=/绝对路径/cmake`；如 ARM 工具链不在 `PATH`，可设置 `ARM_GNU_BIN=/工具链/bin`。

## STM32F103CBT6 + LR2012 ping-pong 配置

`LR2012` 是 LR2021 的衍生型号，除 2.4 GHz HF 通路（引脚 31/32）不连接外，SPI 命令和寄存器与 LR2021 相同。ping-pong 使用 868 MHz Sub-GHz 频段，不依赖 HF 通路，因此直接复用 LR2021 驱动。CMake 传 `-DRAC_RADIO=lr2012` 时会自动归入 LR20xx 族，并定义 `LR2021`、`LR20XX` 宏。

### 编译

```bash
rm -rf build
cmake -S examples -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DBOARD=STM32F103CB \
  -DRAC_RADIO=lr2012 \
  -DLEGACY_EVK_LR20XX=OFF
cmake --build build --target ping_pong
```

也可以直接使用脚本（`lr2012` 默认使用 `LEGACY_EVK_LR20XX=OFF`，即 LR2012 EVK/XIAO 的 DIO8 中断）：

```bash
./build.sh lr2012 ping_pong
```

### 角色配置（Master / Slave）

角色在**编译时**通过 `PING_PONG_START_AS_SLAVE` 指定，默认 `0`，即 Master：

| 角色 | CMake 参数 | 上电行为 |
|------|------------|----------|
| **Master（默认）** | 不传，或 `-DPING_PONG_START_AS_SLAVE=OFF` | 立即发送 252 字节 `0x55`；收到 252 字节 `0x88` 后包序号递增 |
| **Slave** | `-DPING_PONG_START_AS_SLAVE=ON`（或 `=1`） | 只监听；收到 `0x55` 后回复 252 字节 `0x88` |

两块板必须分别编译、分别烧录不同角色的固件，建议使用不同构建目录：

```bash
# Master（默认）
rm -rf build-master && cmake -S examples -B build-master -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel  -DBOARD=STM32F103CB -DRAC_RADIO=lr2012 -DLEGACY_EVK_LR20XX=OFF && cmake --build build-master --target ping_pong

# Slave
rm -rf build-slave && cmake -S examples -B build-slave -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel -DBOARD=STM32F103CB -DRAC_RADIO=lr2012 -DLEGACY_EVK_LR20XX=OFF -DPING_PONG_START_AS_SLAVE=ON && cmake --build build-slave --target ping_pong
```

使用 `build.sh` 时，通过 `BUILD_DIR` 区分两个固件：

```bash
# Master（默认）
BUILD_DIR=build-master ./build.sh lr2012 ping_pong

# Slave
BUILD_DIR=build-slave \
PING_PONG_START_AS_SLAVE=ON \
./build.sh lr2012 ping_pong
```

可选参数：

- `-DSLAVE_PROCESSING_TIME_MS=500`：设置 Slave 收到 Master 数据后回复前的等待时间，单位 ms，默认 `100`。该值应小于前导码搜索超时（255 个符号，SF9/125kHz 下约 1s），否则 Master 可能已超时。
- Master 与 Slave 两端的 `RF_FREQ_IN_HZ`、SF、BW、CR、Preamble、CRC、IQ 必须保持一致。

> 角色是编译期宏，不是运行时切换。修改角色或 `SLAVE_PROCESSING_TIME_MS` 后需要重新 configure 并编译；不要复用另一角色的构建目录。建议先给 Slave 上电，再给 Master 上电。

### 接线

与 STM32F103C8T6 驱动 LR2021 的参考配置一致：

| STM32F103CBT6 | 射频芯片 | 功能 | 说明 |
|---------------|----------|------|------|
| PA4 | NSS | SPI 片选 | — |
| PA5 | SCK | SPI 时钟 | — |
| PA6 | MISO | SPI MISO | — |
| PA7 | MOSI | SPI MOSI | — |
| PA0 | BUSY | 射频忙信号 | — |
| PB1 | DIOX | 射频中断 | 固件同时把 DIO8/DIO9 配为 IRQ，两种 EVK 都可用 |
| **PB14** | **NRST** | 射频复位 | F103 参考配置 |
| PA8 | — | LED_TX | 发送指示 |
| PB15 | — | LED_RX | 接收指示 |
| PA9 | UART_TX | 调试串口 | 115200 8N1 |
| PA10 | UART_RX | 调试串口 | — |

> **注意**：STM32F103C8T6/CBT6 的 ping-pong 与其他示例相同，射频 `NRST` 接 **PB14**。

### 验证

```bash
# 仓库结构与文档检查
python tools/validate_repository.py

# 隔离构建 STM32F103CBT6 + LR2012：Master（默认）
RADIO=lr2012 bash tools/build_ping_pong.sh

# 隔离构建 Slave
RADIO=lr2012 PING_PONG_START_AS_SLAVE=ON bash tools/build_ping_pong.sh
```

#### 启动与运行日志

两块板均使用 **115200 8N1** 调试串口。上电后会先打印编译时间和当前工作模式，例如 Master：

```text
INFO: compile time: Oct 27 2026 14:30:31
INFO: work mode: master
INFO: starting ping-pong as master
INFO: sending 252 bytes of 0x55 (delay=0ms)
INFO: TXDONE: packet #1 sent (252 bytes of 0x55)
INFO: receiving...
INFO: RXDONE: packet #1 received, size=252, RSSI=-42 dBm, SNR=9 dB
```

Slave 端会把 `work mode` 打印为 `slave`，收到 Master 的 `0x55` 后回复 252 字节 `0x88`，同样会打印 `TXDONE` 和 `RXDONE`。

启动日志中不再输出 `boot: ...`、`smtc_rac_init`、`USP/RAC Version`、`Defined Hook IDs` / `RP_HOOK_*`、`usp/rac: transaction is starting` 和 `payload is correct` 等调试信息。

- `TXDONE: packet #N` 中的 `N` 是累计发送包序号。
- `RXDONE: packet #N` 中的 `N` 是累计接收包序号，后面的 `RSSI`/`SNR` 为本次接收的测量值。
- Master 期望收到全部为 `0x88` 的 252 字节载荷；Slave 期望收到全部为 `0x55` 的 252 字节载荷。
- 若两端都烧成 Master，会看到类似
  `ERROR: unexpected payload (size=252, first=0x55, expected 252 bytes of 0x88)`，
  说明接收端角色配置错了。

本次配置的实测编译结果：

- `ping_pong`：Master（默认）Flash **48880 B / 64 KB**，Slave Flash **48800 B / 64 KB**；两者 RAM 均为 **7824 B / 20 KB**，0 warning、0 error。
- 当前 F1 链接脚本仍按 64 KB 上限，CBT6 可正常烧录运行；如需用满 CBT6 的 128 KB，需要另行调整链接脚本。

编译通过只代表代码与链接配置正确，不等于完成烧录、启动、射频互通、距离、功耗和法规验证；上板前请确认 3.3 V 供电、天线连接和 868 MHz 频段合规。

## WSL2 下映射 ST-LINK 与串口

WSL2 默认看不到 Windows 的 USB 设备，ST-LINK 和 USB 转串口都需要先在 Windows 侧用 `usbipd-win` 映射到 WSL，再在 WSL 内使用 `st-flash`、`st-info` 或串口工具。以下以 Windows 10/11 + WSL2 + Ubuntu 22.04/24.04 为例。

### 1. Windows 侧安装 usbipd-win

以管理员身份打开 PowerShell：

```powershell
winget install --interactive --exact dorssel.usbipd-win
```

安装后重新打开 PowerShell，确认 WSL 为版本 2，并查看 USB 设备：

```powershell
wsl -l -v
usbipd --version
usbipd list
```

`usbipd list` 会列出 `BUSID`、`VID:PID`、设备名和状态。ST-LINK 通常显示为 `STMicroelectronics ST-LINK/V2`、`ST-LINK/V2-1` 或 `ST-LINK/V3`；USB 转串口通常显示为 `USB-SERIAL CH340`、`CP210x`、`FTDI` 等。

### 2. WSL 侧安装 USB/IP 客户端

```bash
sudo apt update
sudo apt install -y linux-tools-generic hwdata usbutils stlink-tools python3-serial
```

Ubuntu 的 `usbip` 通常不在默认 `PATH`，创建链接：

```bash
sudo update-alternatives --install /usr/local/bin/usbip usbip \
  "$(ls /usr/lib/linux-tools/*/usbip | tail -n1)" 20
usbip version
```

> 如果 `ls /usr/lib/linux-tools/*/usbip` 找不到文件，先执行 `sudo apt install --reinstall linux-tools-generic`。如果 `usbipd attach` 提示 WSL 内核不支持 USB/IP，先在 Windows 执行 `wsl --update`，再重启 WSL。

### 3. Windows 侧把设备挂载到 WSL

在管理员 PowerShell 中，将 `usbipd list` 里的 `BUSID` 替换到下面命令。`bind` 每个设备只需执行一次，重启后仍然有效：

```powershell
usbipd bind --busid 2-2
usbipd bind --busid 3-1
```

每次重新插拔设备或重启 WSL 后，需要重新 `attach`：

```powershell
usbipd attach --wsl --busid 2-2
usbipd attach --wsl --busid 3-1
```

需要自动重连时：

```powershell
usbipd attach --wsl --busid 2-2 --auto-attach
```

解除映射：

```powershell
usbipd detach --busid 2-2
```

示例中 `2-2` 为 ST-LINK，`3-1` 为 USB 转串口，请以实际 `usbipd list` 输出为准。`attach` 成功后，`usbipd list` 的 `STATE` 应显示为 `Attached`。

### 4. 在 WSL 中确认设备

```bash
# ST-LINK：应看到 0483:3748、0483:374b、0483:374e 等
lsusb

# USB 转串口：应出现 /dev/ttyUSB0 或 /dev/ttyACM0
ls -l /dev/ttyUSB* /dev/ttyACM*
dmesg | tail -20
```

### 5. 查询已映射设备的序号与序列号

仓库提供 `build.sh devices`，直接列出当前 WSL 中可用的 ST-LINK 和 USB 串口。每条记录都包含从 1 开始的序号和序列号：

```bash
./build.sh devices          # 同时查询 ST-LINK 和串口
./build.sh devices stlink   # 只查询 ST-LINK
./build.sh devices uart     # 只查询 USB 串口
```

示例输出：

```text
ST-LINK  index=1  serial=0671FF495648807567102644  version=V2J38S7
ST-LINK  index=2  serial=066DFF515055657867152019  version=V3J7M3
UART     index=1  serial=0001  device=/dev/ttyUSB0  description=USB-SERIAL CH340
```

说明：

- `index` 是本次查询结果中的序号，从 1 开始，仅用于人工和脚本选择设备。
- `serial` 是设备序列号。ST-LINK 的序列号可直接传给 `st-flash --serial`，也可用序号传给 `./build.sh flash --stlink`。
- UART 记录额外给出 `device`（`/dev/ttyUSB*` 或 `/dev/ttyACM*`），串口工具使用该节点。
- 默认只列出 USB 串口，不列出 WSL 自带的 `/dev/ttyS*`；需要时加 `--all`。

需要脚本取值时：

```bash
# 取第 1 个 ST-LINK 的序列号
./build.sh devices stlink --index 1 --serial-only

# 取第 1 个串口的设备节点
./build.sh devices uart --index 1 --device-only

# JSON 输出
./build.sh devices --json
```

不使用封装脚本时，也可以直接查询：

```bash
# ST-LINK：每块 probe 输出一个 serial 字段
st-info --probe

# USB 串口：查看序列号和设备节点
python3 -m serial.tools.list_ports -v
```

如果只看到 `Found 0 stlink programmers` 或 `No ST-LINK probes found.`，说明 WSL 中没有可用的 ST-LINK。回到第 3 步检查 `usbipd list` 是否为 `Attached`，并在 WSL 中用 `lsusb` 确认设备已经出现。

`序号` 从 1 开始，只用于区分设备；`st-flash` 通过 `--serial` 指定 ST-LINK，串口工具通过 `/dev/ttyUSB*` 或 `/dev/ttyACM*` 指定设备。

### 6. 串口权限与调试

把当前用户加入 `dialout` 组：

```bash
sudo usermod -aG dialout "$USER"
```

执行后从 Windows 运行 `wsl --shutdown`，再重新打开 WSL 生效。临时使用也可以：

```bash
sudo chmod 666 /dev/ttyUSB0
```

以 115200 8N1 打开调试串口：

```bash
python3 -m serial.tools.miniterm /dev/ttyUSB0 115200
# 或
minicom -D /dev/ttyUSB0 -b 115200
```

### 7. 指定 ST-LINK 烧录

`build.sh flash` 封装了 `st-flash --connect-under-reset write`，支持用查询结果中的序号或完整序列号选择 ST-LINK：

```bash
# 按序号选择第 1 块 ST-LINK
./build.sh flash build-master/ping_pong.bin --stlink 1

# 按完整序列号选择
./build.sh flash build-master/ping_pong.bin \
  --stlink 0671FF495648807567102644

# 指定其它烧录地址（默认 0x08000000）
./build.sh flash build-master/ping_pong.bin 0x08000000 --stlink 2
```

实际执行的命令等价于：

```bash
st-flash --connect-under-reset --serial 0671FF495648807567102644 \
  write build-master/ping_pong.bin 0x08000000
```

烧录 Slave：

```bash
./build.sh flash build-slave/ping_pong.bin --stlink 2
```

也可以把序列号写进 CMake 缓存，然后使用 `flash_<target>` 目标：

```bash
cmake -S examples -B build-master -G Ninja \
  -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DBOARD=STM32F103CB \
  -DRAC_RADIO=lr2012 \
  -DLEGACY_EVK_LR20XX=OFF \
  -DSTLINK_SERIAL=0671FF495648807567102644

cmake --build build-master --target flash_ping_pong
```

更换 ST-LINK 时重新执行 `cmake ... -DSTLINK_SERIAL=<新序列号>` 更新缓存，或在 `build.sh flash` 中直接传 `--stlink`。

> `--serial`/`--stlink` 只用于选择 ST-LINK，不改变烧录地址；`0x08000000` 是 STM32F103 的 Flash 起始地址。同时连接多块 ST-LINK 时必须指定，否则可能烧错板子。`--stlink` 的短数字参数按序号解释，完整序列号按序列号解释。如果提示 `LIBUSB_ERROR_ACCESS`，可临时使用 `sudo "$(command -v st-flash)" ...`，或检查 WSL 中的 udev 权限。


## 代码入口

`examples/CMakeLists.txt` 为每个示例创建独立目标。已验证的 `ping_pong` 入口链为：

```text
STM32F103 Reset_Handler -> examples/main.c:main
  -> main_ping_pong -> HAL/RAC 初始化 -> ping_pong_init
  -> 打开 RAC radio context -> 配置 LoRa transaction -> 提交 TX/RX
  -> smtc_rac_run_engine -> Radio Planner -> RALF/RAL -> LR20xx/LR11xx 驱动与板级 HAL
```

详见[代码入口](docs/CODE_ENTRY.zh.md)和[架构说明](docs/ARCHITECTURE.zh.md)。

## 验证

```bash
python tools/validate_repository.py
bash tools/build_ping_pong.sh
RADIO=lr2012 bash tools/build_ping_pong.sh                                    # Master
RADIO=lr2012 PING_PONG_START_AS_SLAVE=ON bash tools/build_ping_pong.sh  # Slave
```

`tools/build_ping_pong.sh` 在临时目录中执行干净构建，不会改动工作区的 `build/`、`build-local/`、`build-master/` 或 `build-slave/`。详细工具版本、尺寸、哈希和已知警告见[验证与复现](docs/VALIDATION.zh.md)。

## 常见问题

- CMake 低于 3.25：升级 CMake，或通过 `CMAKE_BIN` 指定新版可执行文件。
- 找不到 `arm-none-eabi-gcc`：安装 ARM GNU Toolchain，或设置 `ARM_GNU_BIN`。
- 旧 `build/` 报源码目录不一致：不要复用已提交的历史缓存，使用 `build-local/` 或新的构建目录。
- LR11xx 构建兼容提醒：驱动会提示新版同步字 API 要求芯片固件不低于 0x303；确认真实芯片固件后再决定是否定义 `LR11XX_DISABLE_WARNINGS`，本仓库验证不会静默屏蔽该提醒。

提交变更时应记录 MCU、射频芯片、目标、完整命令、工具链版本、警告/错误、产物哈希及硬件结果。自动构建不能替代烧录、启动、引脚、射频互通、距离、功耗和法规验证。
