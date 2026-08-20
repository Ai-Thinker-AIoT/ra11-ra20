[![English](https://img.shields.io/badge/English-README-green)](README.md)

# 统一软件平台（USP）

> USP v1.0.0

本仓库面向安信可 Ra-11/Ra-20 模组开发，包含 Semtech Unified Software Platform（USP）、Radio Access Component（RAC）、Radio Planner、RAL/RALF、LR11xx/LR20xx/SX126x 驱动、LoRa Basics Modem 4.9.0、STM32 示例和 Zephyr 模块描述。

## 支持范围

- MCU：STM32F103CB、NUCLEO-L476、NUCLEO-L073（不同组合的验证程度不同）。
- 射频芯片：LR1110、LR1120、LR1121、LR2021、LR2022、SX1261、SX1262、SX1268。
- 示例：ping-pong、周期上行、RTToF、PER、FSK/FLRC、LR-FHSS、频谱扫描、多协议、LCTT、连续波、CAD、硬件 Modem 等。
- 根许可证为 Clear BSD；第三方组件条款见 `LICENSES.txt`，各子组件的许可证文件仍然有效。

“可构建”不等于完成硬件验证。不同射频前端、晶振、PA、天线、区域频段和固件版本需要各自验证。

## 推荐构建路径

安装 CMake 3.25 或更高版本、Ninja 和 ARM GNU Toolchain，然后在 Linux/WSL 中执行：

```bash
chmod +x build.sh
./build.sh lr1121 ping_pong
```

默认组合为 `STM32F103CB + LR1121 + ping_pong`，输出写入 `build-local/`。仓库中已提交的 `build/` 是历史产物，包含原开发机的 CMake 缓存路径，不应作为新环境的构建目录。

其他示例：

```bash
./build.sh examples-list
BOARD=NUCLEO_L476 ./build.sh lr2021 periodical_uplink
```

如 CMake 不在 `PATH`，可设置 `CMAKE_BIN=/绝对路径/cmake`；如 ARM 工具链不在 `PATH`，可设置 `ARM_GNU_BIN=/工具链/bin`。

## 代码入口

`examples/CMakeLists.txt` 为每个示例创建独立目标。已验证的 `ping_pong` 入口链为：

```text
STM32F103 Reset_Handler -> examples/main.c:main
  -> main_ping_pong -> HAL/RAC 初始化 -> ping_pong_init
  -> 打开 RAC radio context -> 配置 LoRa transaction -> 提交 TX/RX
  -> smtc_rac_run_engine -> Radio Planner -> RALF/RAL -> LR11xx 驱动与板级 HAL
```

详见[代码入口](docs/CODE_ENTRY.zh.md)和[架构说明](docs/ARCHITECTURE.zh.md)。

## 验证

```bash
python tools/validate_repository.py
bash tools/build_ping_pong.sh
```

第二条命令在临时目录中执行干净构建，不会改动工作区的 `build/` 或 `build-local/`。详细工具版本、尺寸、哈希和已知警告见[验证与复现](docs/VALIDATION.zh.md)。

## 常见问题

- CMake 低于 3.25：升级 CMake，或通过 `CMAKE_BIN` 指定新版可执行文件。
- 找不到 `arm-none-eabi-gcc`：安装 ARM GNU Toolchain，或设置 `ARM_GNU_BIN`。
- 旧 `build/` 报源码目录不一致：不要复用已提交的历史缓存，使用 `build-local/` 或新的构建目录。
- LR11xx 构建兼容提醒：驱动会提示新版同步字 API 要求芯片固件不低于 0x303；确认真实芯片固件后再决定是否定义 `LR11XX_DISABLE_WARNINGS`，本仓库验证不会静默屏蔽该提醒。

提交变更时应记录 MCU、射频芯片、目标、完整命令、工具链版本、警告/错误、产物哈希及硬件结果。自动构建不能替代烧录、启动、引脚、射频互通、距离、功耗和法规验证。
