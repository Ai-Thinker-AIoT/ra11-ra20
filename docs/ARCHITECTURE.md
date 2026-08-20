[![中文](https://img.shields.io/badge/中文-文档-blue)](ARCHITECTURE.zh.md)

# Architecture

## Layer map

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
LR11xx/LR20xx/SX126x drivers
              |
              v
radio_hal + smtc_hal + STM32 HAL/CMSIS
```

- **Applications:** CMake creates a standalone firmware target per example. `examples/main.c` is a compile-time dispatcher; each `main_*` owns application policy.
- **RAC API/core:** Applications open priority-scoped radio contexts and submit non-blocking transactions. RAC validates/contextualizes operations and drives callbacks.
- **Radio Planner:** Arbitrates timed radio transactions and IRQ completion across clients and priorities.
- **RALF/RAL:** Selects the radio family and maps generic access to chip-specific capabilities.
- **Drivers and board transport:** LR11xx/LR20xx/SX126x drivers encode commands; `examples/radio_hal` and the selected `smtc_hal_*` implementation provide SPI, GPIO, timing, interrupts, watchdog, and board pin mapping.
- **Protocol and integration:** `protocols/lbm_lib` contains LoRa Basics Modem; `zephyr/module.yml` exposes the repository as a Zephyr module. These are distinct from the verified bare-metal ping-pong path.

## Build selection

`BOARD` chooses the STM32 toolchain/HAL/linker script, `RAC_RADIO` chooses the radio family and driver, and the CMake target chooses the application. The verified combination is STM32F103CB + LR1121 + `ping_pong`. The optional `axk_cmd_test` target is registered only when its complete source set exists; this repository does not contain that set.

## Boundaries and limitations

The root Clear BSD license covers Semtech code subject to its terms; `LICENSES.txt` and component licenses govern bundled third-party code. Build success validates compilation and linking only. Board wiring, radio firmware compatibility, RF front end, region, antenna, interoperability, power, and certification remain hardware responsibilities.
