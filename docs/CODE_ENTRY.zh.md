[![English](https://img.shields.io/badge/English-Docs-green)](CODE_ENTRY.md)

# 代码入口

已验证目标为 `BOARD=STM32F103CB`、`RAC_RADIO=lr1121` 的 `ping_pong`。

1. `examples/smtc_hal_f1/cmake_stm32f1_toolchain.cmake` 选择 `startup_stm32f103xb.s` 和 STM32F103 链接脚本；`Reset_Handler` 完成系统/运行库初始化后进入 `examples/main.c` 的 `main()`。
2. `examples/CMakeLists.txt` 以 `MAKEFILE_APP=PING_PONG` 创建 `ping_pong`，直接编译分发入口及 `main_examples/ping_pong_example` 下的三个源码文件。
3. `main()` 分发到 `main_ping_pong()`；它初始化 MCU 和 RAC、配置 LED、初始化 ping-pong 状态，然后循环喂看门狗并调用 `smtc_rac_run_engine()`。
4. `ping_pong_init()` 打开高优先级 RAC radio context，设置 LoRa 缓冲区、参数和前后回调，再调度第一次发送或接收事务。
5. `smtc_rac_submit_radio_transaction()` 把任务交给 Radio Planner；事务后回调处理发送完成、收到数据、超时、中止和 CRC 错误，并调度下一次操作。

```text
Reset_Handler -> main -> main_ping_pong
  -> hal_mcu_init + smtc_rac_init
  -> ping_pong_init -> smtc_rac_open_radio -> 配置 context
  -> smtc_rac_submit_radio_transaction
  -> Radio Planner / IRQ -> 事务后回调 -> 下一次 TX 或 RX
  -> 主循环：看门狗 + smtc_rac_run_engine
```

以上证据同时绑定源码和真实构建，仅对应一个目标；其他示例会选择不同的 `main_*`，需要分别验证。
