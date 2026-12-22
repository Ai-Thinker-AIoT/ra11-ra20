# CAD 示例（STM32F103CBT6 + LR1121 / LR2012 / LR2021 / LR2022）

本文档说明 `examples/main_examples/cad_example` 用例的用途、目标芯片和 MCU、
编译参数、硬件接线以及运行验证方法。

## 1. 用例简介

CAD（Channel Activity Detection，信道活动检测）用于检测当前 LoRa 信道中是否
存在前导码。示例通过 Semtech RAC/RAL 接口周期性执行 CAD，并在调试串口打印
每次检测的结果：

- `>>> CAD #N: POSITIVE ...`：检测到 LoRa 前导码
- `>>> CAD #N: NEGATIVE ...`：未检测到前导码
- `>>> CAD #N: ABORTED ...`：本次检测被中止
- 同时统计 positive / negative 次数和最近一次 positive 的序号

默认上电后自动开始检测，不需要按键触发。TX 指示灯（PA8）在 CAD 进行期间点亮，
检测完成后熄灭。

## 2. 目标芯片与 MCU

### 2.1 被驱动的射频芯片

| 射频芯片 | 芯片系列 / 驱动 | CMake `RAC_RADIO` | 板型/中断选项 | 说明 |
|----------|-----------------|-------------------|---------------|------|
| **LR2012** | LR20xx（复用 LR2021 驱动，定义 `LR2021`） | `lr2012` | `-DLEGACY_EVK_LR20XX=OFF`（DIO8） | LR2021 衍生型号，无 2.4 GHz HF 通路；Sub-GHz 用法与 LR2021 一致 |
| **LR2021** | LR20xx | `lr2021` | 老版 EVK / 安信可 Ra-20：`-DLEGACY_EVK_LR20XX=ON`（DIO9）；XIAO/WIO：`OFF`（DIO8） | 本用例默认支持 |
| **LR2022** | LR20xx | `lr2022` | `-DLEGACY_EVK_LR20XX=ON`（DIO9） | 本用例默认支持 |
| **LR1121** | LR11xx | `lr1121` | 无 `LEGACY_EVK_LR20XX` 选项，DIO1 接 PB1 | 安信可 Ra-11 / Ra-11H；引脚与 LR20xx 兼容 |

> **关于 LR1121 的构建：** LR1121 的官方驱动、RAL 和 RAC 均提供 LoRa CAD
> 接口，硬件接线也与 LR20xx 相同。但当前仓库的 `examples/CMakeLists.txt`
> 只对 LR20xx 系列（`lr2012` / `lr2021` / `lr2022`）注册了 `cad` 构建目标。
> 若需要在 LR1121 上编译本用例，需要在 `examples/CMakeLists.txt` 中 `cad`
> 目标的条件里加入 `lr1121`（或参考 RAL CAD API 自行调用）；本示例目录本身
> 不修改该构建文件。

`LR2012`/`LR2021`/`LR2022` 的 BSP 会同时把芯片的 **DIO8 和 DIO9** 配置为 IRQ
输出，因此 `LEGACY_EVK_LR20XX` 与板子实际引出的 DIO 不一致时仍可收到中断。
LR2012 与 LR2021 引脚定义完全相同，仅 2.4 GHz HF 通路（引脚 31/32）不连接；
CAD 示例使用 868 MHz Sub-GHz，可直接按 LR2021 接线。

### 2.2 主控 MCU

| 项目 | 配置 |
|------|------|
| MCU 型号 | **STM32F103CBT6**（LQFP48，Cortex-M3） |
| CMake 板型 | `-DBOARD=STM32F103CB` |
| 链接脚本 | `STM32F103XB_FLASH.ld`（64 KB Flash / 20 KB RAM，兼容 STM32F103C8T6） |
| 调试串口 | USART1：PA9(TX) / PA10(RX)，115200 8N1 |
| 烧录接口 | SWD：PA13(SWDIO) / PA14(SWCLK)，建议同时接 NRST |

> 注意：`BOARD` 必须写 `STM32F103CB`，不能写 `STM32F103CBT6` 或 `STM32F103C8`。

## 3. 编译方法

### 3.1 使用 `build.sh`（推荐）

在仓库根目录执行：

```bash
# LR2012（DIO8，LR2012 EVK / XIAO）
BUILD_DIR=build-cad-lr2012 ./build.sh lr2012 cad

# LR2021（老版 EVK / 安信可 Ra-20，DIO9）
BUILD_DIR=build-cad-lr2021 ./build.sh lr2021 cad

# LR2022（老版 EVK，DIO9）
BUILD_DIR=build-cad-lr2022 ./build.sh lr2022 cad
```

编译产物位于对应的 `BUILD_DIR` 下：`cad`（ELF 可执行文件）、`cad.bin`、`cad.hex`。

### 3.2 直接使用 CMake 和 Ninja

```bash
# LR2012
rm -rf build-cad-lr2012
cmake -S examples -B build-cad-lr2012 -G Ninja \
  -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DBOARD=STM32F103CB \
  -DRAC_RADIO=lr2012 \
  -DLEGACY_EVK_LR20XX=OFF
cmake --build build-cad-lr2012 --target cad
```

LR2021 / LR2022 只需替换 `-DRAC_RADIO`，并将 `-DLEGACY_EVK_LR20XX` 设为与板子
匹配的值（老版 EVK / Ra-20 为 `ON`；XIAO / WIO 为 `OFF`）：

```bash
# LR2021（老版 EVK / Ra-20）
rm -rf build-cad-lr2021
cmake -S examples -B build-cad-lr2021 -G Ninja \
  -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DBOARD=STM32F103CB \
  -DRAC_RADIO=lr2021 \
  -DLEGACY_EVK_LR20XX=ON
cmake --build build-cad-lr2021 --target cad
```

```bash
# LR2022
rm -rf build-cad-lr2022
cmake -S examples -B build-cad-lr2022 -G Ninja \
  -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DBOARD=STM32F103CB \
  -DRAC_RADIO=lr2022 \
  -DLEGACY_EVK_LR20XX=ON
cmake --build build-cad-lr2022 --target cad
```

可选的 CAD 结束动作（`TYPES_OF_CAD`）通过 `-DTYPE_OF_CAD=` 配置：

| `TYPE_OF_CAD` | 行为 |
|---------------|------|
| `CAD_ONLY` | 默认，完成 CAD 后停止射频 |
| `CAD_RX` | CAD 后进入接收 |
| `CAD_LBT` | CAD 后进行发射（当前版本该模式不可用，见 `doc/KNOWN_LIMITATIONS.md`） |

### 3.3 编译前的 CAD 射频参数

参数位于 `examples/main_examples/cad_example/app_cad.h`：

| 参数 | 默认值 | 说明 |
|------|--------|------|
| `FREQ_IN_HZ` | `868123000` | 868.123 MHz（Sub-GHz） |
| `LORA_SPREADING_FACTOR` | `RAL_LORA_SF9` | LoRa SF9 |
| `LORA_BANDWIDTH` | `RAL_LORA_BW_125_KHZ` | 125 kHz |
| `LORA_CODING_RATE` | `RAL_LORA_CR_4_6` | 4/6 |
| `LORA_SYNCWORD` | `0x12` | 同步字 |
| `LORA_PREAMBLE_LENGTH` | `255` | 前导码长度（符号） |
| `TX_OUTPUT_POWER_DBM` | `15` | 发射功率（dBm） |
| `PAYLOAD_SIZE` | `252` | 载荷长度 |
| `CAD_DELAY_MS` | `1000` | 两次 CAD 之间的间隔 |
| `CAD_DURATION_MS` | `1000` | 单次 CAD 超时 |
| `LORA_IQ` | `false` | 正常 IQ |
| `LORA_CRC` | `true` | 开启 CRC |

两块板做 CAD 检测/发射联调时，频率、SF、BW、同步字必须一致。

## 4. 硬件接线（STM32F103CBT6）

### 4.1 射频 SPI 与控制引脚

| STM32F103CBT6 引脚 | 射频芯片引脚 | 功能 | 说明 |
|--------------------|--------------|------|------|
| PA4 | NSS / CS | SPI 片选 | 软件片选，空闲为高 |
| PA5 | SCK | SPI 时钟 | SPI 模式 0 |
| PA6 | MISO | SPI MISO | — |
| PA7 | MOSI | SPI MOSI | — |
| PB14 | NRST / RESET | 射频复位 | 低电平有效 |
| PB1 | DIOX（DIO1 / DIO8 / DIO9） | 射频中断 | 上升沿触发；LR20xx 同时配置 DIO8/DIO9 |
| PA0 | BUSY | 射频忙信号 | LR11xx / LR20xx 通用 |
| 3.3V | 3V3 | 电源 | 只能 3.3 V，禁止 5 V |
| GND | GND | 地 | 必须与 MCU 共地 |

### 4.2 调试、指示与烧录引脚

| STM32F103CBT6 引脚 | 连接 | 功能 | 说明 |
|--------------------|------|------|------|
| PA9 | USB-TTL RX | USART1_TX | 115200 8N1 |
| PA10 | USB-TTL TX | USART1_RX | 115200 8N1 |
| PA8 | LED + 限流电阻到 GND | LED_TX | CAD 执行期间点亮 |
| PB15 | LED + 限流电阻到 GND | LED_RX | 本用例未使用 |
| PA13 | ST-Link SWDIO | SWD 数据 | 烧录/调试 |
| PA14 | ST-Link SWCLK | SWD 时钟 | 烧录/调试 |
| NRST | ST-Link NRST（可选） | 复位 | 建议连接，便于 connect-under-reset |

### 4.3 各芯片接线要点

- **LR2012**：按 LR2021 接线；DIO8 或 DIO9 任选其一带到 PB1 均可。
  HF 通路（引脚 31/32）不连接，Sub-GHz 天线接对应 868 MHz 端口。
- **LR2021 / LR2022**：老版 EVK / 安信可 Ra-20 的 IRQ 通常是 DIO9，XIAO/WIO
  通常是 DIO8。固件同时把 DIO8、DIO9 配为 IRQ，接其中任意一个到 PB1 即可。
- **LR1121**：DIO1 接到 PB1。天线开关/LNA 由 LR11xx 驱动和板级配置处理，
  不需要额外 MCU 控制引脚。
- **供电**：MCU 与射频共用 3.3 V，靠近射频 VDD 放 100 nF + 10 µF 去耦；
  发射瞬间电流较大，供电留足余量。
- **天线**：必须接与频点匹配的天线（本示例默认 868 MHz），不能悬空。
- **DIO2 / DIO3 等未使用引脚**：保持悬空，不要接到 MCU。
- **上电前检查**：3.3 V 与 GND 不短路，NSS 空闲为高，NRST 空闲为高。

## 5. 烧录与运行

### 5.1 烧录

```bash
# 使用 build.sh（自动使用 --connect-under-reset）
./build.sh flash build-cad-lr2012/cad.bin

# 或直接使用 st-flash
st-flash --connect-under-reset write build-cad-lr2012/cad.bin 0x08000000

# 或使用 STM32_Programmer_CLI
STM32_Programmer_CLI -c port=SWD -w build-cad-lr2012/cad.bin 0x08000000 -v -rst
```

### 5.2 运行

1. 按第 4 节完成接线，先给 MCU 和射频上电。
2. 烧录 `cad.bin` 后复位运行。
3. 打开串口（115200 8N1），应看到类似日志：

```text
INFO: CAD initialized - starting CAD detection
INFO: >>> CAD #1: NEGATIVE (0 positive, 1 negative, Last positive: #0)
INFO: >>> CAD #2: NEGATIVE (0 positive, 2 negative, Last positive: #0)
INFO: >>> CAD #3: POSITIVE (1 positive, 2 negative, Last positive: #3)
...
```

4. 观察 PA8 LED：每次 CAD 执行期间点亮，结束后熄灭。

### 5.3 验证 CAD 阳性/阴性

- **无发射源**：周围没有同频 LoRa 前导码时，日志持续显示 `NEGATIVE`。
- **有发射源**：使用另一块 STM32F103CBT6 + LR2012/LR2021/LR1121 运行
  `ping_pong` 的 master 固件（默认 868.123 MHz、SF9、BW125、CR4/6、
  前导码 255 符号、252 字节载荷），或任意同参数 LoRa 发射机。CAD 板在发射
  期间应出现 `POSITIVE`。
- 若两块板距离很近，可适当拉开 1~3 m，避免近场饱和；两块板必须使用相同
  频点、SF、BW 和同步字。

## 6. 常见问题

| 现象 | 排查方向 |
|------|----------|
| 串口无输出 | PA9/PA10 是否交叉连接、是否共地、波特率是否 115200 |
| 初始化失败 / 读不到芯片 | SPI 四线、NRST、BUSY、3.3 V 供电和共地是否正常 |
| 一直 `NEGATIVE` | 发射源参数（频点/SF/BW/同步字/前导码）是否一致；天线是否接好；发射源是否确实在发送 |
| 反复复位 / 看门狗复位 | 主循环是否被长延时阻塞；DIO 中断线是否接对；本示例主循环已去掉长睡眠并加入 IRQ 电平补偿 |
| 编译报未知板型 | `BOARD` 必须是 `STM32F103CB` |
| 编译报未知目标 `cad` | 当前 `cad` 目标只在 `RAC_RADIO=lr2012/lr2021/lr2022` 时注册；LR1121 需先扩展 `examples/CMakeLists.txt` 条件 |
| 射频类型不匹配 | `RAC_RADIO` 必须与实际芯片一致：`lr1121`、`lr2012`、`lr2021` 或 `lr2022` |
| `CAD_LBT` 模式无效 | 当前版本 LBT 模式不可用，保持默认 `CAD_ONLY` |

## 7. 相关文件

| 文件 | 说明 |
|------|------|
| `main_cad.c` | 主循环、HAL 初始化和自动启动 CAD |
| `app_cad.c` / `app_cad.h` | CAD 事务配置、回调、统计和射频参数 |
| `examples/modem_pinout.h` | STM32F103CBT6 与射频的引脚定义 |
| `examples/radio_hal/ral_lr20xx_bsp.c` | LR20xx BSP（DIO8/DIO9 IRQ、射频前端等） |
| `examples/radio_hal/ral_lr11xx_bsp.c` | LR11xx BSP（LR1121 天线/LNA/PA 配置） |
