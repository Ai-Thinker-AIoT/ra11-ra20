#!/usr/bin/env python3
"""List ST-LINK probes and USB serial ports visible in WSL or Linux.

Every device is numbered from 1 and reported together with its serial number,
so the same device can be selected unambiguously when several are connected.
The ST-LINK list is read from ``st-info --probe``; serial ports are read from
pyserial when available and from sysfs/udev otherwise.

Examples:
    python3 tools/wsl_devices.py
    python3 tools/wsl_devices.py stlink
    python3 tools/wsl_devices.py uart
    python3 tools/wsl_devices.py stlink --index 1 --serial-only
"""

from __future__ import annotations

import argparse
import json
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path
from typing import Any


class DeviceError(RuntimeError):
    """A required helper tool is missing or failed."""


def _stlink_environment(executable: str) -> dict[str, str]:
    """Return an environment that loads a custom-prefix libstlink if present.

    stlink built from source with e.g. ``-DCMAKE_INSTALL_PREFIX=$HOME/.local``
    is installed without an RPATH, so the dynamic loader otherwise picks the
    distro's older ``libstlink.so.1`` and fails with an undefined symbol.
    """
    environment = os.environ.copy()
    try:
        binary = Path(executable).resolve()
    except OSError:
        return environment

    libdir = binary.parent.parent / "lib"
    if not (libdir / "libstlink.so.1").exists():
        return environment

    entries = [
        entry
        for entry in environment.get("LD_LIBRARY_PATH", "").split(os.pathsep)
        if entry
    ]
    if str(libdir) not in entries:
        environment["LD_LIBRARY_PATH"] = os.pathsep.join([str(libdir), *entries])
    return environment


def _run(
    command: list[str],
    env: dict[str, str] | None = None,
) -> subprocess.CompletedProcess[str]:
    try:
        return subprocess.run(
            command,
            capture_output=True,
            text=True,
            timeout=15,
            check=False,
            env=env,
        )
    except FileNotFoundError as exc:
        raise DeviceError(f"command not found: {command[0]}") from exc
    except subprocess.TimeoutExpired as exc:
        raise DeviceError(f"command timed out: {' '.join(command)}") from exc


def _first_error_line(text: str) -> str:
    for line in text.splitlines():
        line = line.strip()
        if line and "Found 0 stlink programmers" not in line:
            return line
    return "unknown error"


def list_stlink() -> list[dict[str, str]]:
    """Return ST-LINK probes in st-info order, each with index and serial."""
    executable = shutil.which("st-info")
    if executable is None:
        raise DeviceError(
            "st-info not found; install stlink-tools (sudo apt install stlink-tools)"
        )

    result = _run(
        [executable, "--probe"],
        env=_stlink_environment(executable),
    )
    output = "\n".join(part for part in (result.stdout, result.stderr) if part)
    devices: list[dict[str, str]] = []
    version = ""

    # st-info prints one block per probe:
    #   version: V2J38S7
    #   serial:  0671FF495648807567102644
    #   flash:   ...
    for raw_line in output.splitlines():
        line = raw_line.strip()
        version_match = re.match(r"version:\s*(\S+)", line)
        if version_match:
            version = version_match.group(1)
            continue
        serial_match = re.match(r"serial:\s*(\S+)", line)
        if serial_match:
            devices.append(
                {
                    "serial": serial_match.group(1),
                    "version": version,
                }
            )
            version = ""

    if devices:
        return devices
    if "Found 0 stlink programmers" in output:
        return []
    if result.returncode != 0:
        raise DeviceError(f"st-info --probe failed: {_first_error_line(output)}")
    return []


def _is_usb_tty(device: str) -> bool:
    """WSL exposes USB-UARTs as ttyUSB/ttyACM; ttyS* are virtual ports."""
    return device.startswith("/dev/ttyUSB") or device.startswith("/dev/ttyACM")


def _udev_properties(device: str) -> dict[str, str]:
    executable = shutil.which("udevadm")
    if executable is None:
        return {}
    result = _run([executable, "info", "--query=property", "--name", device])
    if result.returncode != 0:
        return {}
    properties: dict[str, str] = {}
    for line in result.stdout.splitlines():
        key, separator, value = line.partition("=")
        if separator:
            properties[key] = value
    return properties


def _serial_from_udev(device: str) -> str:
    properties = _udev_properties(device)
    for key in ("ID_SERIAL_SHORT", "ID_USB_SERIAL_SHORT", "ID_SERIAL"):
        value = properties.get(key, "").strip()
        if value:
            return value
    return ""


def _serial_from_by_id(device: str) -> str:
    by_id = Path("/dev/serial/by-id")
    if not by_id.is_dir():
        return ""
    try:
        target = Path(device).resolve()
    except OSError:
        return ""
    for link in sorted(by_id.iterdir()):
        try:
            if link.resolve() == target:
                return link.name
        except OSError:
            continue
    return ""


def _serial_for(device: str) -> str:
    return _serial_from_udev(device) or _serial_from_by_id(device)


def _uart_from_sysfs(include_all: bool) -> list[dict[str, str]]:
    patterns = ["ttyUSB*", "ttyACM*"]
    if include_all:
        patterns.append("ttyS*")

    devices: list[dict[str, str]] = []
    seen: set[str] = set()
    for pattern in patterns:
        for path in sorted(Path("/dev").glob(pattern), key=lambda item: item.name):
            device = str(path)
            if device in seen:
                continue
            seen.add(device)
            properties = _udev_properties(device)
            devices.append(
                {
                    "device": device,
                    "serial": _serial_from_udev(device) or _serial_from_by_id(device),
                    "description": properties.get("ID_MODEL", ""),
                }
            )
    return devices


def list_uart(include_all: bool = False) -> list[dict[str, str]]:
    """Return USB-UART ports sorted by device node, each with index and serial."""
    try:
        from serial.tools import list_ports  # type: ignore[import-not-found]
    except ImportError:
        devices = _uart_from_sysfs(include_all)
    else:
        devices = []
        for info in list_ports.comports():
            device = info.device
            if not include_all and not _is_usb_tty(device):
                continue
            devices.append(
                {
                    "device": device,
                    "serial": info.serial_number or _serial_for(device),
                    "description": info.description or "",
                }
            )

    devices.sort(key=lambda item: item["device"])
    return devices


def _number(devices: list[dict[str, str]]) -> list[dict[str, str]]:
    for index, device in enumerate(devices, 1):
        device["index"] = str(index)
    return devices


def _emit_human(stlink: list[dict[str, str]], uart: list[dict[str, str]]) -> None:
    for device in stlink:
        version = f"  version={device['version']}" if device.get("version") else ""
        print(
            f"ST-LINK  index={device['index']}  "
            f"serial={device['serial']}{version}"
        )
    for device in uart:
        description = (
            f"  description={device['description']}"
            if device.get("description")
            else ""
        )
        print(
            f"UART     index={device['index']}  "
            f"serial={device['serial'] or '(none)'}  "
            f"device={device['device']}{description}"
        )


def _parse_args(argv: list[str]) -> argparse.Namespace:
    parser = argparse.ArgumentParser(
        description="List ST-LINK probes or USB serial ports visible in WSL/Linux."
    )
    parser.add_argument(
        "mode",
        nargs="?",
        default="all",
        choices=("all", "stlink", "uart"),
        help="device type to list (default: all)",
    )
    parser.add_argument(
        "--index",
        type=int,
        help="1-based device index used with --serial-only or --device-only",
    )
    parser.add_argument(
        "--serial-only",
        action="store_true",
        help="print only the serial number selected by --index (ST-LINK)",
    )
    parser.add_argument(
        "--device-only",
        action="store_true",
        help="print only the device node selected by --index (UART)",
    )
    parser.add_argument(
        "--json",
        action="store_true",
        help="print machine-readable JSON instead of a table",
    )
    parser.add_argument(
        "--all",
        dest="include_all",
        action="store_true",
        help="also list virtual /dev/ttyS* ports (UART mode)",
    )
    args = parser.parse_args(argv)

    if args.serial_only and args.device_only:
        parser.error("--serial-only and --device-only are mutually exclusive")
    if (args.serial_only or args.device_only) and args.index is None:
        parser.error("--serial-only/--device-only require --index")
    if args.serial_only and args.mode == "uart":
        parser.error("--serial-only is only valid for ST-LINK devices")
    if args.device_only and args.mode == "stlink":
        parser.error("--device-only is only valid for UART devices")
    if args.index is not None and args.index < 1:
        parser.error("--index must be 1 or greater")
    return args


def main(argv: list[str] | None = None) -> int:
    args = _parse_args(argv if argv is not None else sys.argv[1:])

    stlink: list[dict[str, str]] = []
    uart: list[dict[str, str]] = []
    stlink_error = ""

    if args.mode in ("all", "stlink"):
        try:
            stlink = _number(list_stlink())
        except DeviceError as exc:
            stlink_error = str(exc)
            if args.mode == "stlink":
                print(f"error: {stlink_error}", file=sys.stderr)
                return 2

    if args.mode in ("all", "uart"):
        uart = _number(list_uart(args.include_all))

    if args.serial_only or args.device_only:
        devices = stlink if args.serial_only else uart
        if not devices:
            print(
                f"error: no {'ST-LINK' if args.serial_only else 'UART'} device found",
                file=sys.stderr,
            )
            return 1
        if args.index > len(devices):
            print(
                f"error: device index {args.index} is out of range; "
                f"found {len(devices)} device(s)",
                file=sys.stderr,
            )
            return 1
        selected = devices[args.index - 1]
        value = selected["serial"] if args.serial_only else selected["device"]
        if not value:
            print(
                f"error: device {args.index} has no serial number",
                file=sys.stderr,
            )
            return 1
        print(value)
        return 0

    if stlink_error:
        print(f"warning: {stlink_error}", file=sys.stderr)

    if args.json:
        print(
            json.dumps(
                {
                    "stlink": stlink,
                    "uart": uart,
                    "error": stlink_error or None,
                },
                ensure_ascii=False,
                indent=2,
            )
        )
    else:
        _emit_human(stlink, uart)
        if args.mode == "stlink" and not stlink:
            print("No ST-LINK probes found.", file=sys.stderr)
        if args.mode == "uart" and not uart:
            print("No USB serial ports found.", file=sys.stderr)
        if args.mode == "all" and not stlink and not uart:
            print("No ST-LINK probes or USB serial ports found.", file=sys.stderr)

    if args.mode == "stlink":
        return 0 if stlink else 1
    if args.mode == "uart":
        return 0 if uart else 1
    return 0 if (stlink or uart) else 1


if __name__ == "__main__":
    sys.exit(main())
