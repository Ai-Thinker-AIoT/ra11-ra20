[![中文](https://img.shields.io/badge/中文-文档-blue)](CODE_ENTRY.zh.md)

# Code entry

The verified target is `ping_pong` for `BOARD=STM32F103CB` and `RAC_RADIO=lr1121`.

1. `examples/smtc_hal_f1/cmake_stm32f1_toolchain.cmake` selects `startup_stm32f103xb.s` and the STM32F103 linker script. `Reset_Handler` performs system/runtime initialization and reaches `main()` in `examples/main.c`.
2. `examples/CMakeLists.txt` creates `ping_pong` with `MAKEFILE_APP=PING_PONG` and directly compiles the dispatcher plus the three files under `main_examples/ping_pong_example`.
3. `main()` dispatches to `main_ping_pong()`. It initializes the MCU and RAC, configures LEDs, initializes ping-pong state, then repeatedly reloads the watchdog and calls `smtc_rac_run_engine()`.
4. `ping_pong_init()` opens a high-priority RAC radio context, assigns LoRa buffers/parameters and pre/post callbacks, then schedules the first TX or RX transaction.
5. `smtc_rac_submit_radio_transaction()` passes work to Radio Planner. The post-transaction callback handles TX complete, RX packet, timeout, abort, and CRC error and schedules the next operation.

```text
Reset_Handler -> main -> main_ping_pong
  -> hal_mcu_init + smtc_rac_init
  -> ping_pong_init -> smtc_rac_open_radio -> configure context
  -> smtc_rac_submit_radio_transaction
  -> Radio Planner / IRQ -> post callback -> next TX or RX
  -> main loop: watchdog + smtc_rac_run_engine
```

This is source- and build-linked evidence for one target. Other examples select different `main_*` functions and must be validated separately.
