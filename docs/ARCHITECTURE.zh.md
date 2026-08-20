[![English](https://img.shields.io/badge/English-Docs-green)](ARCHITECTURE.md)

# 架构说明

## 分层结构

```text
examples/main.c + main_examples/*
              |
              v
        smtc_rac_api
              |
              v
 smtc_rac + radio_planner
              |
              v
       RALF -> RAL
              |
              v
LR11xx/LR20xx/SX126x 驱动
              |
              v
radio_hal + smtc_hal + STM32 HAL/CMSIS
```

- **应用层：** CMake 为每个示例创建独立固件目标；`examples/main.c` 是编译期分发器，各 `main_*` 负责应用策略。
- **RAC API/核心：** 应用按优先级打开 radio context 并提交非阻塞事务，RAC 校验并组织操作及回调。
- **Radio Planner：** 在不同客户端和优先级之间仲裁定时射频事务与 IRQ 完成事件。
- **RALF/RAL：** 选择射频系列，把通用访问映射到芯片能力。
- **驱动与板级传输：** LR11xx/LR20xx/SX126x 驱动编码命令；`examples/radio_hal` 和所选 `smtc_hal_*` 实现 SPI、GPIO、定时、中断、看门狗与板级引脚映射。
- **协议与集成：** `protocols/lbm_lib` 包含 LoRa Basics Modem，`zephyr/module.yml` 将仓库暴露为 Zephyr 模块；它们不同于本次验证的裸机 ping-pong 路径。

## 构建选择

`BOARD` 选择 STM32 工具链、HAL 和链接脚本，`RAC_RADIO` 选择射频系列及驱动，CMake 目标选择应用。已验证组合是 STM32F103CB + LR1121 + `ping_pong`。可选 `axk_cmd_test` 仅在完整源码集存在时注册；本仓库未包含该源码集。

## 边界与限制

根 Clear BSD 许可证按其条款覆盖 Semtech 代码，打包的第三方代码受 `LICENSES.txt` 和各组件许可证约束。构建成功只证明编译和链接；板级接线、射频固件兼容性、前端、区域、天线、互通、功耗和认证仍需硬件验证。
