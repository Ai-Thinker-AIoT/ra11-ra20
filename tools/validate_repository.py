#!/usr/bin/env python3
"""Validate repository structure and documented technical evidence."""

from __future__ import annotations

import re
import sys
from pathlib import Path


ROOT = Path(__file__).resolve().parents[1]
ERRORS: list[str] = []


def require(condition: bool, message: str) -> None:
    if not condition:
        ERRORS.append(message)


def read(relative: str) -> str:
    path = ROOT / relative
    require(path.is_file(), f"missing file: {relative}")
    return path.read_text(encoding="utf-8", errors="replace") if path.is_file() else ""


cmake = read("examples/CMakeLists.txt")
require("cmake_minimum_required(VERSION 3.25)" in cmake, "unexpected CMake minimum version")
for board in ("NUCLEO_L073", "NUCLEO_L476", "STM32F103CB"):
    require(board in cmake, f"missing board selection: {board}")
for radio in ("lr1110", "lr1120", "lr1121", "lr2012", "lr2021", "lr2022", "sx1261", "sx1262", "sx1268"):
    require(radio in cmake, f"missing radio selection: {radio}")

targets = set(re.findall(r"add_example\(\s*([A-Za-z0-9_]+)", cmake))
require("ping_pong" in targets, "missing ping_pong CMake target")
require(len(targets) >= 18, f"unexpectedly few example targets: {len(targets)}")
for token in sorted(set(re.findall(r"\$\{CMAKE_CURRENT_SOURCE_DIR\}/([A-Za-z0-9_./-]+)", cmake))):
    if token.rstrip("/") == "main_examples/axk_cmd_example":
        continue
    require((ROOT / "examples" / token.rstrip("/")).exists(), f"CMake path does not exist: examples/{token}")

require("set(AXK_DEMO_AVAILABLE TRUE)" in cmake, "missing optional AXK source guard")
require("if(AXK_DEMO_AVAILABLE)" in cmake, "AXK target is not conditionally registered")
require("if(TARGET axk_cmd_test)" in cmake, "all_examples does not guard optional AXK target")

entry = read("examples/main.c")
ping_main = read("examples/main_examples/ping_pong_example/main_ping_pong.c")
ping_app = read("examples/main_examples/ping_pong_example/app_ping_pong.c")
for symbol in ("main", "main_ping_pong"):
    require(re.search(rf"\b{symbol}\s*\(", entry) is not None, f"entry dispatcher lacks {symbol}()")
for symbol in ("main_ping_pong", "hal_mcu_init", "smtc_rac_init", "ping_pong_init", "smtc_rac_run_engine"):
    require(re.search(rf"\b{symbol}\s*\(", ping_main) is not None, f"ping-pong entry lacks {symbol}()")
for symbol in ("ping_pong_init", "smtc_rac_open_radio", "smtc_rac_get_context", "smtc_rac_submit_radio_transaction"):
    require(re.search(rf"\b{symbol}\s*\(", ping_app) is not None, f"ping-pong app lacks {symbol}()")

required_paths = (
    "examples/mcu_drivers/core/STM32F1xx/startup_stm32f103xb.s",
    "examples/mcu_drivers/core/STM32F1xx/STM32F103XB_FLASH.ld",
    "examples/main_examples/ping_pong_example/app_periodic_uplink.c",
    "smtc_rac_lib/smtc_rac/smtc_rac.c",
    "smtc_rac_lib/radio_planner/src/radio_planner.c",
    "smtc_rac_lib/radio_drivers/lr11xx_driver/src/lr11xx_radio.c",
    "LICENSE.txt",
    "LICENSES.txt",
)
for relative in required_paths:
    require((ROOT / relative).is_file(), f"missing evidence path: {relative}")

require("Clear BSD License" in read("LICENSE.txt"), "root license is not Clear BSD")
for relative in (
    "examples/smtc_hal_f1/cmake_stm32f1_toolchain.cmake",
    "examples/smtc_hal_l4/cmake_stm32l4_toolchain.cmake",
    "examples/smtc_hal_l0_LL/cmake_stm32l0_toolchain.cmake",
):
    toolchain = read(relative)
    require("CMAKE_TRY_COMPILE_TARGET_TYPE STATIC_LIBRARY" in toolchain, f"missing static try-compile: {relative}")
    require("-lstdc++" not in toolchain and "-lsupc++" not in toolchain, f"unused C++ libraries remain: {relative}")

cpp_sources = [*ROOT.rglob("*.cpp"), *ROOT.rglob("*.cc"), *ROOT.rglob("*.cxx")]
require(not cpp_sources, f"unexpected C++ sources found: {len(cpp_sources)}")
build_script = read("build.sh")
require('BUILD_DIR="${BUILD_DIR:-${SCRIPT_DIR}/build-local}"' in build_script, "build.sh does not isolate local output")
require("CMAKE_BIN" in build_script, "build.sh cannot select a CMake executable")
require('"$1" == "devices"' in build_script, "build.sh has no 'devices' command")
require('"$1" == "flash"' in build_script, "build.sh has no 'flash' command")
require("--stlink" in build_script, "build.sh flash cannot select an ST-LINK")
require((ROOT / "tools/wsl_devices.py").is_file(), "missing WSL device query tool")
require("STLINK_SERIAL" in cmake, "CMake flash targets cannot select an ST-LINK")

documents = [ROOT / "README.md", *sorted((ROOT / "docs").glob("*.md"))]
for path in documents:
    name = path.name
    if name.endswith(".zh.md"):
        peer = path.with_name(name.removesuffix(".zh.md") + ".md")
        expected = "[![English](https://img.shields.io/badge/English-"
    else:
        peer = path.with_name(name.removesuffix(".md") + ".zh.md")
        expected = "[![中文](https://img.shields.io/badge/中文-"
    require(peer.is_file(), f"missing bilingual peer for {path.relative_to(ROOT)}")
    first = path.read_text(encoding="utf-8", errors="replace").splitlines()[0]
    require(first.startswith(expected), f"incorrect language badge: {path.relative_to(ROOT)}")

link_pattern = re.compile(r"(?<!!)\[[^]]+\]\(([^)]+)\)")
for path in documents:
    text = path.read_text(encoding="utf-8", errors="replace")
    for target in link_pattern.findall(text):
        target = target.split("#", 1)[0]
        if not target or "://" in target or target.startswith("mailto:"):
            continue
        require((path.parent / target).resolve().exists(), f"broken link in {path.relative_to(ROOT)}: {target}")

if ERRORS:
    for error in ERRORS:
        print(f"FAIL: {error}")
    print(f"Repository validation failed with {len(ERRORS)} error(s).")
    sys.exit(1)

print(f"PASS: validated {len(targets)} example declarations and {len(documents)} bilingual documents.")
