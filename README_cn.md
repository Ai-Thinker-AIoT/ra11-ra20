# Unified Software Platform (USP)

> **USP RELEASE v1.0.0**

> **英文文档：** [README.md](README.md)

---

## 首次使用必读：CMake 开发环境搭建

> **请先阅读环境搭建文档，再编译示例。**  
> 覆盖 Linux / Windows（含 WSL）工具安装、板型与 LoRa 芯片选择、`ping_pong` 双设备编译烧录，以及**新建自定义工程**步骤。  
>
> **文档入口 → [cmake_dev_environment_setup_cn.md](cmake_dev_environment_setup_cn.md)**  
>
> 快速编译示例（Ai-Thinker 板，`STM32F103CB` + `lr1121`）：
> ```bash
> rm -rf build
> cmake -S examples -B build -G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel \
>   -DBOARD=STM32F103CB -DRAC_RADIO=lr1121
> cmake --build build --target ping_pong
> ```
> 产物：`build/ping_pong.bin`、`build/ping_pong.hex`

---

## 概述

USP 为多种调制（LoRa、FSK、LR-FHSS、FLRC）与协议（LoRaWAN）提供射频访问调度与管理抽象层。应用可通过该库申请射频访问、配置收发，并按优先级调度操作。

当前版本 v1.0.0：
- [Changelog](CHANGELOG.md)
- [已知限制](doc/KNOWN_LIMITATIONS.md)
- **[CMake 开发环境搭建说明](cmake_dev_environment_setup_cn.md)** ← 建议优先阅读

### 支持的软件与硬件

本仓库包含 LoRa Basics Modem 4.9.0。

支持的 Semtech 射频：
- 已验证[<sup>1</sup>](#notes)：[LoRa Plus EVK（LoRa Plus Expansion Board + Wio-LR2021）](https://www.semtech.com/products/wireless-rf/lora-plus/lr2021)[<sup>2</sup>](#notes)
- 可编译[<sup>1</sup>](#notes)：[LR11xx shield](https://www.semtech.com/products/wireless-rf/lora-connect/lr1121)
- 可编译[<sup>1</sup>](#notes)：[SX126x shield](https://www.semtech.com/products/wireless-rf/lora-connect/sx1262)

支持的 MCU 开发板：
- 已验证[<sup>1</sup>](#notes)：STMicro NUCLEO-STM32L476RG
- 可能可用[<sup>1</sup>](#notes)：STMicro NUCLEO-STM32L073RZ

#### 说明
> **<sup>1</sup>** `Validated`：通过 Semtech 名义验证；`Buildable`：可编译但未经完整验证，属实验性质；`might work`：仅对 `periodical_uplink` 做过低强度测试。
>
> **<sup>2</sup>WIO-LR2021 中国（CN）版本** ⚠️  
> CN 版本需按 LR2021 数据手册第 134 页将 PA 表配置调整为（CN - 490 MHz）频段以获得最佳性能。详见 [USP Porting Guide](doc/usp_porting_guide.md)。

### 软件组件

| 组件 | 说明 | 文档 |
|------|------|------|
| **USP/RAC Library** | 射频访问组件（RAC）API，含 RAL 与 Semtech 驱动 | **[API 文档 →](smtc_rac_lib/README.md)** |
| **LoRa Basics Modem** | 集成 LoRaWAN 协议栈（v4.9.0） | **[LBM 用户指南 →](protocols/lbm_lib/README.md)** |
| **Semtec Radio Drivers** | 支持芯片的传统驱动 | **[Radio Drivers](smtc_rac_lib/radio_drivers)** |
| **Examples Core** | 演示 RAC API 的示例（裸机，也可用于 USP Zephyr） | **[USP / USP Zephyr Samples →](https://github.com/Lora-net/usp_zephyr/blob/main/samples/usp)** |

架构详见 [USP Zephyr 仓库](https://github.com/Lora-net/usp_zephyr/blob/main/doc/USP_Architecture.md)。

### 主要特性

- **基于优先级的调度** — 可配置优先级管理射频访问
- **多调制支持** — LoRa、FSK、LR-FHSS、FLRC
- **LoRa 能力** — 收发与测距
- **精确时序** — 精确调度射频操作
- **异步操作** — 回调支持非阻塞执行
- **无缝集成** — 基于 Semtech radio planner

## 快速开始

> 环境搭建、编译与新建工程见文首 **[CMake 开发环境搭建说明](cmake_dev_environment_setup_cn.md)**。

### 推荐开发软件

USP 软件测试过的版本大致为：
- gcc 13.3 或更高
- CMake 3.28 或更高
- OpenOCD 0.12 或更高
- Ninja 1.11 或更高

### 可用应用示例

示例说明见：**[USP / USP Zephyr Samples Common Guide →](https://github.com/Lora-net/usp_zephyr/blob/main/samples/usp)**。<br>
下列应用位于 [examples/](examples/) 目录：

#### 测距（RTToF）
- **`rttof_manager`**：RTToF 主设备
- **`rttof_subordinate`**：RTToF 从设备

#### 通信示例
- **`ping_pong`**：Ping-pong 通信
- **`periodical_uplink`**：周期上行
- **`multiprotocol`**：多协议（LoRa + 测距）

#### 误包率（PER）测试
- **`per_tx`** / **`per_rx`**：LoRa PER
- **`per_fsk_tx`** / **`per_fsk_rx`**：FSK PER
- **`per_flrc_tx`** / **`per_flrc_rx`**：FLRC PER

#### 调制示例
- **`lrfhss_tx`**：LR-FHSS 发射

#### 认证与测试
- **`lctt_certif`**：LCTT 认证

#### 进阶示例
- **`spectral_scan`**：频谱扫描
- **`tx_cw`**：连续波发射
- **`direct_driver_access`**：直接驱动访问（RAL/驱动 API）
- **`geolocation`**：LR1110/LR1120 定位相关
- **`hw_modem`**：UART 驱动 USP MCU（当前仅 LBM 较稳定）

### 编译基础

通过 cmake 命令行编译。

#### 目标

[CMakeLists.txt](examples/CMakeLists.txt) 中主要有三类目标：
- `example`：由 `-DAPP=XXX` 选择应用（XXX 为上面应用名大写）
- 各独立示例目标（如 `per_fsk_tx`、`ping_pong`）
- `all_examples`：编译所有预定义示例目标

cmake 配置日志会打印 Available examples 列表。

编译 `periodical_uplink` 示例：
```
rm -Rf build/ ; cmake -L -S examples  -B build -DCMAKE_BUILD_TYPE=MinSizeRel -DBOARD=NUCLEO_L476 -DRAC_RADIO=lr2021 -G Ninja; cmake --build build --target periodical_uplink
```
或：
```
rm -Rf build/ ; cmake -L -S examples  -B build -DAPP=PERIODICAL_UPLINK -DCMAKE_BUILD_TYPE=MinSizeRel -DBOARD=NUCLEO_L476 -DRAC_RADIO=lr2021 -G Ninja; cmake --build build --target example
```

编译全部预定义目标：
```
rm -Rf build/ ; cmake -L -S examples  -B build -DCMAKE_BUILD_TYPE=MinSizeRel -DBOARD=NUCLEO_L476 -DRAC_RADIO=lr2021 -G Ninja; cmake --build build --target all_examples
```

rttof 从设备示例：
```
rm -Rf build/ ; cmake -L -S examples  -B build -DCMAKE_BUILD_TYPE=MinSizeRel -DBOARD=NUCLEO_L476 -DRAC_RADIO=lr2021 -DRANGING_DEVICE_MODE=SUBORDINATE -DCONTINUOUS_RANGING=false -G Ninja; cmake --build build --target rttof_subordinate
```

`geolocation` 与 `hw_modem` 不在 `all_examples` 中，需指定 `-DAPP=xxx`：

``` bash
rm -Rf build/ ; cmake -L -S examples  -B build -DAPP=GEOLOCATION -DCMAKE_BUILD_TYPE=MinSizeRel -DBOARD=NUCLEO_L476 -DRAC_RADIO=lr1120 -G Ninja; cmake --build build --target geolocation
```

```
rm -Rf build/ ; cmake -L -S examples  -B build -DAPP=HW_MODEM -DCMAKE_BUILD_TYPE=MinSizeRel -DBOARD=NUCLEO_L476 -DRAC_RADIO=lr2021 -DLBM_GEOLOCATION=OFF -G Ninja; cmake --build build --target hw_modem
```

#### cmake 编译符号与 C 宏

- 有 cmake 符号时，用 `-D` 传入（如 `-DBOARD=NUCLEO_L476`）。
- 部分宏尚未做成 cmake 选项时，可通过 `CFLAGS` 与 `-UCMAKE_C_FLAGS` 传递（如 LoRaWAN 密钥与区域）。
- `-DAPP=xxx` 行为见 [examples/CMakeLists.txt](examples/CMakeLists.txt)。

编译时请查看日志中激活的 cmake 符号。

### 在 NUCLEO-STM32L476RG 上编译

需选择 `-DBOARD=NUCLEO_L476`：
```bash
rm -Rf build/ ; cmake -L -S examples  -B build -DAPP=PERIODICAL_UPLINK -DCMAKE_BUILD_TYPE=MinSizeRel -DBOARD=NUCLEO_L476 -DRAC_RADIO=lr2021 -G Ninja; cmake --build build --target periodical_uplink
```

选项：
- **`RAC_RADIO`**：目标射频（`sx1261`、`sx1262`、`sx1268`、`lr1110`、`lr1120`、`lr1121`、`lr2021`）
- **`BOARD`**：`NUCLEO_L476`
- 其它选项与具体示例相关

openocd 烧录示例：
```
openocd -f interface/stlink.cfg -f target/stm32l4x.cfg -c "adapter serial 0671FF495648807567102644" -c "program build/periodical_uplink verify reset exit"
```

### 在 NUCLEO-L073RZ 上编译并烧录 periodical_uplink

说明：
- 仅对 periodical_uplink 做过低强度验证。
- 需 `-DBOARD=NUCLEO_L073`。
- 需关闭 Store & Forward。

```
rm -Rf build/ ; cmake -L -S examples  -B build -DCMAKE_BUILD_TYPE=MinSizeRel -DBOARD=NUCLEO_L073 -DRAC_RADIO=lr2021 -DLBM_STORE_AND_FORWARD=OFF -G Ninja; cmake --build build --target periodical_uplink
```

``` bash
rm -Rf build/ ; cmake -L -S examples  -B build -DCMAKE_BUILD_TYPE=MinSizeRel -DBOARD=NUCLEO_L073 -DRAC_RADIO=lr2021 -DLBM_STORE_AND_FORWARD=OFF -G Ninja; cmake --build build --target lctt_certif
```

```
openocd -f interface/stlink.cfg -f target/stm32l0_dual_bank.cfg -c "adapter serial 066DFF515055657867152019" -c "adapter speed 500" -c "reset_config srst_only connect_assert_srst" -c "init" -c "program build/periodical_uplink verify reset exit"
```

注意：并非所有示例都能在 NUCLEO-L073RZ 上编译；仅 periodical_uplink 做过测试。

## WSL2 映射 ST-LINK 与串口

WSL2 默认看不到 Windows 的 USB 设备。先在管理员 PowerShell 中用 `usbipd-win` 绑定并挂载设备：

```powershell
usbipd list
usbipd bind --busid 2-2
usbipd attach --wsl --busid 2-2
```

再在 WSL 中查询已映射设备（输出序号和序列号）：

```bash
./build.sh devices          # ST-LINK 和 USB 串口
./build.sh devices stlink   # 仅 ST-LINK
./build.sh devices uart     # 仅 USB 串口
```

按序号或序列号指定 ST-LINK 烧录：

```bash
./build.sh flash build-master/ping_pong.bin --stlink 1
./build.sh flash build-master/ping_pong.bin --stlink 0671FF495648807567102644
```

等价的直接命令为：

```bash
st-flash --connect-under-reset --serial 0671FF495648807567102644 \
  write build-master/ping_pong.bin 0x08000000
```

完整的 Windows 侧安装、`usbipd bind/attach`、串口权限、CMake `-DSTLINK_SERIAL` 和常见问题见 [README.zh.md 的 WSL2 章节](README.zh.md#wsl2-下映射-st-link-与串口)。

## 示例（Samples）

更多构建与使用说明见 [USP Zephyr Sample Documentation](https://github.com/Lora-net/usp_zephyr/blob/main/samples/usp)。

## 移植指南

[USP 移植](doc/usp_porting_guide.md)：移植到其它 MCU / 射频 PCB。  
[LBM 到 USP 移植](doc/usp_lbm_porting_guide.md)：将已有 LoRa Basics Modem 应用迁到 USP。

## 故障排查

以下为使用 RAC API 或 LoRa Basics Modem（LBM）时可能触发 panic 的部分情况。panic 表示软件处于无效状态，多数与 `smtc_rac_context_t` 或 LBM 配置组合不当有关。打印格式：
```
Modem panic: function():line_number end of message
```
可按函数名与行号定位；必要时用调试器查看调用链。

主要 RAC API Panic：

### `ERROR: Modem panic: rp_hook_init:<line number>`
对同一优先级再次调用 `smtc_rac_open_radio(priority)`。见 `smtc_rac_lib/radio_planner/src/radio_planner.c` 的 `rp_hook_init`。确保两次 `smtc_rac_open_radio` 优先级不同。

### `ERROR: Modem panic: radio_access_id is out of range`
API 传入了无效 `radio_access_id`。应使用 `smtc_rac_open_radio()` 返回的 ID，且未对其调用 `smtc_rac_close_radio()`。

### `ERROR: Modem panic: smtc_rac_submit_radio_transaction:<line number>`
`smtc_rac_context_t` 某字段填写错误，常见为 RX 缓冲大小。见 `smtc_rac_lib/smtc_rac/smtc_rac.c`。需保证 `size_of_rx_payload_buffer >= max_rx_size`（如 LoRa：`ctx->smtc_rac_data_buffer_setup.size_of_rx_payload_buffer >= ctx->radio_params.lora.max_rx_size`）。

### `HARDFAULT_Handler`
常因调用空回调。可能来自 `smtc_rac_rp_callback`。确保 `ctx->scheduler_config.callback_post_radio_transaction != NULL`。

## 许可证

Clear BSD License.  
Copyright Semtech Corporation.
