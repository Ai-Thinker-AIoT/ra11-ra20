# CMake Development Environment Setup

> Chinese version: [cmake_dev_environment_setup_cn.md](cmake_dev_environment_setup_cn.md)

This document explains how to set up a **CMake cross-compilation environment** for this repository (USP / RAC example projects), covering both **Linux** and **Windows**. It uses `examples/main_examples/ping_pong_example` as an example to describe compilation and firmware artifacts, and explains how to **create a custom example project** within this repository.

---

## Obtain the SDK (Clone the Repository)

Before development, clone this project from GitHub (Ai-Thinker Ra-11 / Ra-20 USP / RAC SDK):

| Method | URL |
|------|------|
| SSH | `git@github.com:Ai-Thinker-Open/ra11-ra20.git` |
| HTTPS | `https://github.com/Ai-Thinker-Open/ra11-ra20.git` |

```bash
# Choose any directory, e.g. ~/project
mkdir -p ~/project && cd ~/project

# SSH (recommended if GitHub SSH keys are configured)
git clone git@github.com:Ai-Thinker-Open/ra11-ra20.git

# Or use HTTPS
# git clone https://github.com/Ai-Thinker-Open/ra11-ra20.git

cd ra11-ra20
```

All subsequent `cmake` / `ninja` commands in this document are run from the repository root (the directory that contains `examples/` and `smtc_rac_lib/`).

> **Tip**: If Git is not installed yet, install dependencies per **Section 3 (Linux)** or **Section 4 (Windows)** below, then return here to clone.

---

## 1. Scope

### 1.1 Supported MCUs

This project selects the MCU and corresponding HAL / toolchain via the CMake option `-DBOARD=`. Currently supported:

| `-DBOARD=` value | MCU / Board | HAL directory | Notes |
|-----------------|--------------|----------|------|
| `STM32F103CB` | STM32F103CBT6 (commonly used on Ai-Thinker Ra-11 / Ra-20 boards) | `examples/smtc_hal_f1` | **Default recommendation for this repository** |
| `NUCLEO_L476` | ST NUCLEO-L476RG | `examples/smtc_hal_l4` | Commonly used for Semtech official validation |
| `NUCLEO_L073` | ST NUCLEO-L073RZ | `examples/smtc_hal_l0_LL` | Supported, with less validation coverage |

> **Note**: After changing `BOARD`, you must **re-run cmake configuration** (clear or use a new `build/` directory is recommended); otherwise the old toolchain cache may be reused.

### 1.2 Supported LoRa Radio Chips (Drivers)

Select the radio chip via `-DRAC_RADIO=`. The following driver families are integrated in this project:

| `-DRAC_RADIO=` | Chip family | Typical modules / use cases |
|----------------|----------|-----------------|
| `lr1121` | LR11xx | Ai-Thinker **Ra-11** **Ra-11H** |
| `lr2021` | LR20xx | Ai-Thinker **Ra-20** **Ra-20H** |
| `sx1262` / `sx1268` | SX126x | Ai-Thinker **Ra-01S** **Ra-01SH** |

The corresponding drivers and abstraction layers are located at:

- `smtc_rac_lib/radio_drivers/` — register-level chip drivers  
- `smtc_rac_lib/smtc_ral/` — Radio Abstraction Layer (RAL)  
- `smtc_rac_lib/smtc_rac/` — Radio Access Controller (RAC / USP)

Some examples are only available for specific chips (for example, `cad_side_detector` supports `lr2021`/`lr2022`/`lr1121`; `direct_driver_access` and `cad` are mainly for LR20xx). After cmake configuration, the terminal prints *Available examples*; use the actual list as the source of truth.

---

## 2. Tool Overview (Common to Both Platforms)

Whether on Linux or Windows, the CMake cross-compilation flow is essentially the same:

```text
Source code (C/ASM)
    → cmake configuration (select BOARD / RAC_RADIO / toolchain)
    → ninja (or Make) build
    → arm-none-eabi-gcc links ELF
    → arm-none-eabi-objcopy generates .hex / .bin
    → (optional) st-flash / STM32CubeProgrammer flash
```

| Tool | Purpose |
|------|------|
| **ARM GNU Toolchain** (`arm-none-eabi-gcc`, etc.) | Cross-compiler, assembler, and linker for Cortex-M |
| **arm-none-eabi-objcopy** | Converts ELF to Intel HEX (`.hex`) or raw binary (`.bin`) |
| **CMake** (≥ 3.25, required by this project) | Generates the build system (Ninja / Makefile) and manages dependencies and board/chip options |
| **Ninja** (recommended) or Make | Executes build commands; Ninja is faster with clearer logs |
| **Git** | Fetch and manage source code |
| **stlink-tools** (`st-flash`) or **STM32CubeProgrammer** | Write firmware to MCU Flash via ST-Link |
| **Serial terminal** (minicom / screen / PuTTY / serial assistant) | View logs and verify examples such as ping-pong |

Optional:

| Tool | Purpose |
|------|------|
| **ccache** | Speed up repeated builds |
| **OpenOCD / gdb-multiarch** | Online debugging (not required for compilation) |
| **Python3 + pyserial** | Serial scripts, auxiliary flash/log tools |

The official README suggests reference versions roughly as: gcc ≥ 13.3 (distro-provided 10.x usually works), CMake ≥ 3.28 (minimum 3.25 for this project), Ninja ≥ 1.11.

---

## 3. Linux Environment Setup

The following uses Ubuntu / Debian / WSL2 as examples.

### 3.1 Install Dependencies

```bash
sudo apt update
sudo apt install -y \
  gcc-arm-none-eabi \
  binutils-arm-none-eabi \
  gdb-multiarch \
  cmake \
  ninja-build \
  git \
  stlink-tools \
  python3 python3-pip

# Optional
sudo apt install -y ccache
pip3 install --user pyserial
```

### 3.2 Software Package Descriptions

| Package | Purpose |
|--------|------|
| `gcc-arm-none-eabi` | Provides `arm-none-eabi-gcc` / `g++` / `as` to compile STM32 firmware |
| `binutils-arm-none-eabi` | Provides `arm-none-eabi-objcopy`, `objdump`, `size`, etc., to generate hex/bin and inspect section info |
| `cmake` | Reads `examples/CMakeLists.txt`, configures BOARD/RAC_RADIO, and generates `build.ninja` |
| `ninja-build` | Builds targets in parallel by dependency (e.g. `ping_pong`) |
| `stlink-tools` | `st-flash` / `st-info` to flash `.bin` via ST-Link |
| `gdb-multiarch` | Multi-architecture GDB for debugging with OpenOCD/ST-Link (optional) |
| `git` | Version control |
| `python3` + `pyserial` | Auxiliary scripts such as serial monitoring (optional) |

### 3.3 Verify Installation

```bash
arm-none-eabi-gcc --version
arm-none-eabi-objcopy --version
cmake --version          # Recommended ≥ 3.25
ninja --version
st-info --version        # When ST-Link is available
```

If the toolchain is not in the default PATH, set:

```bash
export PATH=/path/to/gcc-arm-none-eabi/bin:$PATH
```

### 3.4 Recommended Workflow (Linux)

```bash
# Assuming cloned to ~/project/ra11-ra20 as above:
cd ~/project/ra11-ra20

# On first run or when changing BOARD / RAC_RADIO, clear old cache
rm -rf build

# Configure (example: STM32F103CB + LR1121)
cmake -S examples -B build \
  -G Ninja \
  -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DBOARD=STM32F103CB \
  -DRAC_RADIO=lr1121

# Build target
cmake --build build --target ping_pong
```

Artifacts are placed in the `build/` directory by default (see Section 5).

For LR20xx (e.g. `lr2021`) with Ai-Thinker / legacy EVK pinout, add:

```bash
cmake -S examples -B build \
  -G Ninja \
  -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DBOARD=STM32F103CB \
  -DRAC_RADIO=lr2021 \
  -DLEGACY_EVK_LR20XX=ON
```

For newer board types such as WIO, set `-DLEGACY_EVK_LR20XX=OFF` as needed.

---

## 4. Windows Environment Setup

On Windows, there are two common approaches: **native Windows**, or **WSL2 (recommended; identical to Linux commands)**.

### 4.1 Option 1: WSL2 (Recommended)

1. Install WSL2 and Ubuntu (Microsoft Store or `wsl --install`).  
2. Inside WSL, install tools following **Section 3 Linux**.  
3. Keep source code on the Linux filesystem (e.g. `~/project/...`); avoid `/mnt/c/...` to prevent slow builds.  
4. ST-Link flashing: use `st-flash` inside WSL (USB passthrough required), or use **STM32CubeProgrammer** on Windows to flash `.bin`/`.hex` generated in WSL (access via `\\wsl$\...` paths).

Build commands are the same as on Linux; use the `cmake` commands from Sections 3.4 / 5 directly.

### 4.2 Option 2: Native Windows

#### 4.2.1 Software to Install

| Software | Purpose | Installation notes |
|------|------|----------|
| **ARM GNU Toolchain** (arm-none-eabi) | Cross-compile for STM32 | Download the Windows build from [ARM Developer](https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads); add `bin` to system PATH after installation |
| **CMake** | Project configuration | Check *Add CMake to the system PATH* during installation; version ≥ 3.25 recommended |
| **Ninja** | Build execution | Download `ninja.exe` to PATH, or use `winget install Ninja-build.Ninja` / Scoop / Chocolatey |
| **Git for Windows** | Fetch source code | Git Bash optional |
| **STM32CubeProgrammer** or **ST-Link Utility / stlink** | Flash firmware | CubeProgrammer official GUI/CLI is the most reliable |
| **Serial tool** (PuTTY, MobaXterm, serial assistant, etc.) | View logs | Select the correct COM port and baud rate |
| (Optional) **Python 3** | Auxiliary scripts | Check Add to PATH; `pip install pyserial` |

Optional IDEs:

- **VS Code / Cursor** + CMake Tools / Cortex-Debug  
- **STM32CubeIDE** (this project is primarily pure CMake; CubeIDE project is not required)

#### 4.2.2 Steps (PowerShell or Git Bash)

1. **Confirm tools are in PATH**

```powershell
arm-none-eabi-gcc --version
cmake --version
ninja --version
```

2. **Enter repository and configure**

```powershell
# Assuming cloned to D:\project\ra11-ra20 as above:
cd D:\project\ra11-ra20

# Clear old cache on first run or when changing chip/board
Remove-Item -Recurse -Force build -ErrorAction SilentlyContinue

cmake -S examples -B build `
  -G Ninja `
  -DCMAKE_BUILD_TYPE=MinSizeRel `
  -DBOARD=STM32F103CB `
  -DRAC_RADIO=lr1121
```

3. **Build example**

```powershell
cmake --build build --target ping_pong
```

4. **Flash (example: STM32CubeProgrammer CLI)**

```text
STM32_Programmer_CLI -c port=SWD -w build\ping_pong.bin 0x08000000 -v -rst
```

Or open `build\ping_pong.hex` / `.bin` in the CubeProgrammer GUI, select ST-Link SWD interface, address `0x08000000`.

> **Tip**: If cmake cannot find the compiler, set first:  
> `$env:Path = "C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\...\bin;" + $env:Path`  
> This project generally sets `arm-none-eabi-gcc` automatically via the toolchain file.

#### 4.2.3 Notes on Using MSYS2 / MinGW

You can also install in MSYS2:

```bash
pacman -S mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja
# For ARM toolchain, still use official arm-none-eabi; do not use host gcc for STM32
```

The cross-compiler must be **arm-none-eabi-***; you cannot use x86_64 gcc to build firmware directly.

---

## 5. Ping-Pong Example: Build and Two-Device Communication

Example source directory: `examples/main_examples/ping_pong_example/`  
CMake target name: `ping_pong`

### 5.1 How Two Devices Work Together

Ping-Pong requires **two boards with different roles**:

| Device | Role | Behavior |
|------|------|------|
| Device A | Master (default) | Sends 252 bytes of `0x55` on power-up, waits for 252 bytes of `0x88` from the other side |
| Device B | Slave | Listens on power-up, replies with 252 bytes of `0x88` after receiving `0x55` |

Radio parameters must match on both sides (frequency, SF, BW, coding rate, sync word, etc.); see `main_ping_pong.h`.

> **Do not** flash default Master firmware on both boards; otherwise both sides send `0x55` and wait for `0x88`, and communication will not work.

### 5.2 Build Commands (Pure CMake)

**Step 1 — Build Device A (Master, default)**

Example for Ra-11 (`lr1121`) + `STM32F103CB`:

```bash
rm -rf build
cmake -S examples -B build \
  -G Ninja \
  -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DBOARD=STM32F103CB \
  -DRAC_RADIO=lr1121

cmake --build build --target ping_pong
```

Artifacts: `build/ping_pong.bin`, `build/ping_pong.hex`. Save/flash to Device A first, for example:

```bash
cp build/ping_pong.bin build/ping_pong_master.bin
cp build/ping_pong.hex build/ping_pong_master.hex
```

**Step 2 — Build Device B (Slave)**

Enable `-DPING_PONG_START_AS_SLAVE=ON` in configuration and rebuild (re-configure required):

```bash
rm -rf build
cmake -S examples -B build \
  -G Ninja \
  -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DBOARD=STM32F103CB \
  -DRAC_RADIO=lr1121 \
  -DPING_PONG_START_AS_SLAVE=ON

cmake --build build --target ping_pong
```

Artifacts are still `build/ping_pong.bin` / `.hex`; flash to Device B.

**Ra-20 (`lr2021`) example:**

```bash
# Master
rm -rf build
cmake -S examples -B build \
  -G Ninja \
  -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DBOARD=STM32F103CB \
  -DRAC_RADIO=lr2021 \
  -DLEGACY_EVK_LR20XX=ON
cmake --build build --target ping_pong
# Save and flash to Device A

# Slave
rm -rf build
cmake -S examples -B build \
  -G Ninja \
  -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DBOARD=STM32F103CB \
  -DRAC_RADIO=lr2021 \
  -DLEGACY_EVK_LR20XX=ON \
  -DPING_PONG_START_AS_SLAVE=ON
cmake --build build --target ping_pong
# Flash to Device B
```

**Do not use this section to test Ai-Thinker boards.** `NUCLEO_L476` targets ST NUCLEO-L476RG; with the current pin configuration in this repository, building `ping_pong` for that board may fail because `HW_MODEM_*` macros are undefined.  
**For Ra-11 / Ra-20, always use `-DBOARD=STM32F103CB` as shown above.**

List available targets for the current configuration:

```bash
cmake --build build --target help
```

### 5.3 Which Firmware Files Are Generated? What Is the Default Format?

After successfully building `ping_pong`, `build/` typically contains:

| File | Format | Description |
|------|------|------|
| `build/ping_pong` (or `ping_pong.elf` depending on generator) | **ELF** | Direct linker output with debug symbols, for GDB |
| `build/ping_pong.bin` | **Raw binary** | Continuous image from Flash start address; commonly used with `st-flash` |
| `build/ping_pong.hex` | **Intel HEX** | Text format with address records; commonly used with CubeProgrammer / some flash tools |

**Default behavior: this project generates both `.hex` and `.bin` in the `add_example()` POST_BUILD step, not just one format.**

Corresponding logic (excerpt from `examples/CMakeLists.txt`):

```cmake
# HEX
COMMAND ${CMAKE_OBJCOPY} -O ihex
        $<TARGET_FILE:${TARGET_NAME}>
        ${CMAKE_BINARY_DIR}/${TARGET_NAME}.hex

# BIN
COMMAND ${CMAKE_OBJCOPY} -O binary -S
        $<TARGET_FILE:${TARGET_NAME}>
        ${CMAKE_BINARY_DIR}/${TARGET_NAME}.bin
```

Therefore:

- **Both flash files are produced at build time**; no extra manual steps are needed.  
- The "default flashable format" depends on the flash tool: CMake's `flash_<target>` uses **`st-flash` + `.bin`**; many GUI tools prefer **`.hex`**. Both are generated; choose based on your tool.

### 5.4 How to Ensure Both hex and bin Are Generated

1. **Use standard project targets (recommended)**  
   Targets registered via `add_example` (e.g. `ping_pong`) already have POST_BUILD configured to **output both hex and bin by default**.

2. **Manual objcopy (for debugging or custom targets)**

```bash
# Assuming ELF is build/ping_pong
arm-none-eabi-objcopy -O ihex   build/ping_pong build/ping_pong.hex
arm-none-eabi-objcopy -O binary -S build/ping_pong build/ping_pong.bin
```

3. **If you only see ELF and no hex/bin**  
   - Confirm you are building an `add_example` target such as `ping_pong`, not a temporary target without POST_BUILD hooks.  
   - Confirm `arm-none-eabi-objcopy` is in PATH (i.e. CMake's `CMAKE_OBJCOPY`).  
   - Check the build log for `Creating ping_pong.hex...` / `Creating ping_pong.bin...`.

### 5.5 Flash and Run

```bash
# Linux: flash bin (address 0x08000000)
cmake --build build --target flash_ping_pong
# or
st-flash --connect-under-reset write build/ping_pong.bin 0x8000000
```

Recommended workflow:

1. Flash **Master** firmware to Device A (without `PING_PONG_START_AS_SLAVE`)  
2. Flash **Slave** firmware to Device B (`-DPING_PONG_START_AS_SLAVE=ON`)  
3. Power on Device B first, then Device A  
4. Open serial port to view logs; you should see successful TX/RX and incrementing counters  

When switching chips (e.g. from `lr1121` to `lr2021`), re-configure before building:

```bash
rm -rf build
cmake -S examples -B build \
  -G Ninja \
  -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DBOARD=STM32F103CB \
  -DRAC_RADIO=lr2021 \
  -DLEGACY_EVK_LR20XX=ON
cmake --build build --target ping_pong
```

---

## 6. Creating a New Project (Custom Example)

In this repository, a "project" corresponds to an example directory under `examples/main_examples/`, registered as an independently buildable target via `add_example()` in `examples/CMakeLists.txt`. Recommended approach: **copy the closest existing example and rename it**, then modify business logic, rather than building HAL/toolchain from scratch.

### 6.1 Directory and File Conventions

Assume the new example is named `hello_lora` (customize as needed; used below):

```text
examples/
├── main.c                          # Common entry; dispatches to each example by MAKEFILE_APP
├── main.h                          # APP IDs and main_xxx() declarations for each example
├── CMakeLists.txt                  # add_example() target registration
└── main_examples/
    └── hello_lora_example/         # New directory
        ├── main_hello_lora.h
        ├── main_hello_lora.c       # Initialize HAL / RAC, main loop
        ├── app_hello_lora.h
        └── app_hello_lora.c        # Radio business logic (TX/RX/CAD, etc.)
```

Reference templates:

| Need | Suggested reference |
|------|----------|
| LoRa TX/RX, state machine | `ping_pong_example` |
| Continuous wave / simple TX | `tx_cw_example` |
| Direct driver API access | `direct_driver_access_example` (mostly LR20xx) |

### 6.2 Steps

**Step 1 — Copy and rename**

```bash
cd examples/main_examples
cp -r ping_pong_example hello_lora_example
cd hello_lora_example
# Rename files as needed, for example:
#   main_ping_pong.c  -> main_hello_lora.c
#   app_ping_pong.c   -> app_hello_lora.c
# And globally replace function names / header filenames / log prefixes
```

**Step 2 — Implement entry function**

Provide the external entry in `main_hello_lora.c` (name must match `main.h` / `main.c`). Typical structure:

```c
void main_hello_lora( void )
{
    hal_mcu_init( );
    smtc_rac_init( );
    /* Initialize LED, buttons, etc. (optional) */
    hello_lora_init( );   /* Implemented in app_hello_lora.c */

    while( true )
    {
        hal_watchdog_reload( );
        smtc_rac_run_engine( );   /* Must be called periodically to drive RAC / radio_planner */
    }
}
```

On the application side, configure LoRa parameters and TX/RX via APIs such as `smtc_rac_open_radio()`, `smtc_rac_get_context()`, and `smtc_rac_submit_radio_transaction()` (follow the style in `app_ping_pong.c`).

**Step 3 — Register APP ID in `examples/main.h`**

Add an **unused** ID at the end of the existing `#define` list and declare the entry:

```c
#define HELLO_LORA 19   /* Value must be unique; do not conflict with existing APPs */

void main_hello_lora( void );
```

**Step 4 — Add branch in `examples/main.c`**

`add_example()` defines `MAKEFILE_APP=HELLO_LORA` for that target; the common `main()` calls your entry based on this:

```c
#elif MAKEFILE_APP == HELLO_LORA
    main_hello_lora( );
```

Place it in the existing `#elif` chain, before the `#else` `#error`.

**Step 5 — Register target in `examples/CMakeLists.txt`**

Add in the "Define all examples" section (adjust paths to your directory):

```cmake
add_example(hello_lora "HELLO_LORA"
    "${CMAKE_CURRENT_SOURCE_DIR}/main_examples/hello_lora_example/main_hello_lora.c;${CMAKE_CURRENT_SOURCE_DIR}/main_examples/hello_lora_example/app_hello_lora.c"
)
target_include_directories(hello_lora PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}/main_examples/hello_lora_example
)
```

Notes:

- First parameter `hello_lora`: Ninja/CMake **target name** (used for build and `flash_hello_lora`)  
- Second parameter `"HELLO_LORA"`: must match the macro name in `main.h` (case-insensitive; cmake uses `TOUPPER` internally)  
- Third parameter: `.c` source files for this example (semicolon-separated); `main.c`, HAL, RAC, etc. are added automatically by `add_example()`  

Optional (for `all_examples` / log hints):

```cmake
# Add hello_lora to ALL_EXAMPLES list
list(APPEND ALL_EXAMPLES hello_lora)

message(STATUS "  - hello_lora       : custom hello LoRa example")
```

If the example only supports certain chips, wrap with a condition, for example:

```cmake
if(${RAC_RADIO} MATCHES "^(lr1121|lr2021)$")
  add_example(hello_lora "HELLO_LORA" "...")
  target_include_directories(hello_lora PRIVATE ...)
endif()
```

**Step 6 — Re-configure and build**

After modifying `CMakeLists.txt` / `main.h` / `main.c`, re-configure:

```bash
rm -rf build
cmake -S examples -B build \
  -G Ninja \
  -DCMAKE_BUILD_TYPE=MinSizeRel \
  -DBOARD=STM32F103CB \
  -DRAC_RADIO=lr1121

cmake --build build --target hello_lora
```

Artifacts:

- `build/hello_lora` (ELF)  
- `build/hello_lora.bin`  
- `build/hello_lora.hex`  

Flash:

```bash
cmake --build build --target flash_hello_lora
# or
st-flash --connect-under-reset write build/hello_lora.bin 0x8000000
```

### 6.3 Checklist

| Item | Description |
|----|------|
| `main.h` APP ID unique | No duplicate with other `#define` values |
| `main.h` declaration and `main.c` branch | Names match `HELLO_LORA` / `main_hello_lora` |
| `add_example` second parameter | Corresponds to `main.h` macro name (e.g. `"HELLO_LORA"`) |
| `target_include_directories` | Can find headers in this directory |
| Main loop calls `smtc_rac_run_engine()` | Otherwise TX/RX callbacks will not run |
| Clear build after changing BOARD/RAC_RADIO | Avoid cache errors |

### 6.4 Not Recommended

- Do not create a separate toolchain/linker script unless you are porting to a new MCU (change `BOARD` / HAL instead of bypassing existing `add_example`).  
- Do not only change `-DAPP=` in the aggregated `example` target without registering an independent target via `add_example` (in daily development, prefer independent targets such as `ping_pong`).  
- Do not put business logic directly in `examples/main.c`; keep it in `main_examples/<your>_example/`.

---

## 7. Common CMake Options Quick Reference

| Option | Meaning | Example |
|------|------|------|
| `-DBOARD=` | MCU board type | `STM32F103CB` / `NUCLEO_L476` / `NUCLEO_L073` |
| `-DRAC_RADIO=` | LoRa chip | `lr1121` / `lr2021` / `sx1262` … |
| `-DCMAKE_BUILD_TYPE=` | Optimization level | `MinSizeRel` (recommended), `Debug`, `Release` |
| `-G Ninja` | Generator | Can also use `Unix Makefiles` |
| `-DLEGACY_EVK_LR20XX=` | LR20xx DIO/board compatibility | `ON` / `OFF` (lr2021/lr2022 only) |
| `-DPING_PONG_START_AS_SLAVE=` | ping_pong role | `OFF`=Master (default), `ON`=Slave |

---

## 8. FAQ

**Q: cmake error "You have to define a -DBOARD=…"**  
A: You must explicitly pass `-DBOARD=STM32F103CB` (or another supported board type).

**Q: cmake error "You must select the radio with -DRAC_RADIO="**  
A: You must pass a valid chip name such as `-DRAC_RADIO=lr1121`.

**Q: After changing chip, still links old driver / abnormal behavior**  
A: Delete `build/` and re-configure. CMakeCache caches old `RAC_RADIO`/`BOARD`.

**Q: Configure/build fails with `-DBOARD=NUCLEO_L476`?**  
A: For Ai-Thinker boards in this repository, use `-DBOARD=STM32F103CB`. `NUCLEO_L476` uses a different HAL; when `HW_MODEM_*` is commented out in the current `modem_pinout.h`, L4 UART may fail to compile. This is not a ping_pong command syntax error, but a board/pin configuration mismatch.

**Q: cmake error cannot find `axk_cmd_example/...`?**  
A: That optional example directory is not in this tree. `CMakeLists.txt` skips that target when source is missing; run `rm -rf build` and re-configure.

**Q: Two boards ping-pong always show `unexpected payload`**  
A: Usually both boards have default Master firmware. Build one with default configuration and the other with `-DPING_PONG_START_AS_SLAVE=ON`, then re-configure and rebuild. A log such as `ERROR: unexpected payload (size=252, first=0x55, expected 252 bytes of 0x88)` means the receiver is also acting as a master (both ends send `0x55`).

**Q: After creating new project, link error `undefined reference to main_xxx`?**  
A: Check that `main.c` has `#elif MAKEFILE_APP == YOUR_APP` calling `main_xxx()`, and that the APP string in `add_example` matches the macro in `main.h`.

**Q: New project builds but radio has no response?**  
A: Confirm the main loop calls `smtc_rac_run_engine()`, and check `RAC_RADIO`, frequency/SF/BW match the hardware antenna.

**Q: How to build on Windows?**  
A: WSL2 is recommended; commands are the same as Linux. Or install the toolchain on native Windows per Section 4.2 and use `cmake` + `ninja` directly.

---

## 9. Related Documents

| Document | Content |
|------|------|
| Root [README.md](README.md) | USP overview, official board support, and example list |
| [examples/main_examples/ping_pong_example/readme.md](examples/main_examples/ping_pong_example/readme.md) | Ping-Pong detailed documentation |
| [examples/main_examples/ping_pong_example/FAQ.md](examples/main_examples/ping_pong_example/FAQ.md) | Ping-Pong FAQ |
| [doc/usp_porting_guide.md](doc/usp_porting_guide.md) | Porting notes and PA/band considerations |

---

*Document applies to: USP/RAC examples (Ai-Thinker boards commonly use `-DBOARD=STM32F103CB`).*
