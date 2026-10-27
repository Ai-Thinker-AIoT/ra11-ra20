#!/usr/bin/env bash
# Build Semtech examples for STM32 (see README.md / examples/CMakeLists.txt).
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
EXAMPLES_SRC="${SCRIPT_DIR}/examples"
BUILD_DIR="${BUILD_DIR:-${SCRIPT_DIR}/build-local}"

# Default board for the Ai-Thinker Ra-11/Ra-20 examples.
BOARD="${BOARD:-STM32F103CB}"
CMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE:-MinSizeRel}"

die() { echo "error: $*" >&2; exit 1; }

# stlink built from source into a custom prefix (e.g. ~/.local) is installed
# without an RPATH.  The dynamic loader then picks the distro's older
# libstlink.so.1 and aborts with "undefined symbol: init_chipids".  When a tool
# lives in <prefix>/bin and <prefix>/lib has libstlink, prefer that library.
prepare_stlink_runtime() {
  local tool path prefix libdir
  local -a tools=(st-info st-flash)
  [[ -n "${ST_FLASH_BIN:-}" ]] && tools+=("$ST_FLASH_BIN")

  for tool in "${tools[@]}"; do
    path="$(command -v "$tool" 2>/dev/null)" || continue
    path="$(readlink -f "$path" 2>/dev/null)" || continue
    [[ -f "$path" ]] || continue

    prefix="${path%/bin/*}"
    [[ "$prefix" != "$path" ]] || continue
    libdir="${prefix}/lib"
    [[ -e "${libdir}/libstlink.so.1" ]] || continue

    case ":${LD_LIBRARY_PATH:-}:" in
      *":${libdir}:"*) ;;
      *) export LD_LIBRARY_PATH="${libdir}${LD_LIBRARY_PATH:+:${LD_LIBRARY_PATH}}" ;;
    esac
  done
}

usage() {
  cat <<'EOF'
Usage:
  ./build.sh examples-list
      Print all chip + example pairs supported by this script (CMake targets).

  ./build.sh <CHIP> <EXAMPLE>
      Configure (if needed) and build one firmware.
      CHIP:    radio from README / CMake -RAC_RADIO= (e.g. lr2012, lr2021, lr1121, lr1110, …)
      EXAMPLE: CMake target name (e.g. ping_pong, cad)

  ./build.sh devices [stlink|uart|all]
      List ST-LINK probes or USB serial ports already mapped into WSL.
      Output contains a 1-based index and the device serial number.

  ./build.sh flash <FIRMWARE.bin> [ADDRESS] [--stlink <INDEX|SERIAL>]
      Flash a raw binary with st-flash --connect-under-reset.
      ADDRESS defaults to 0x08000000.
      --stlink accepts an index from "build.sh devices stlink" or a full
      ST-LINK serial number. With several probes connected, always pass it.

Environment (optional):
  BOARD               Default: STM32F103CB
  CMAKE_BUILD_TYPE    Default: MinSizeRel
  CMAKE_GENERATOR     Default: Ninja
  CMAKE_BIN           CMake executable. Default: cmake
  ARM_GNU_BIN         Directory containing arm-none-eabi-gcc (prepended to PATH)
  BUILD_DIR           Default: <repo>/build-local
  PING_PONG_START_AS_SLAVE
                      0/OFF = master (default), 1/ON = slave
  SLAVE_PROCESSING_TIME_MS
                      Slave reply delay in ms (default: 100)
  ST_FLASH_BIN        st-flash executable. Default: st-flash

Where to find all Ninja/CMake targets:
  - Source of truth: examples/CMakeLists.txt — search for add_executable(,
    add_example(, and add_custom_target(.
  - After configuring: cmake --build build --target help   (Ninja lists targets)

EOF
}

normalize_chip() {
  local c="${1,,}"
  case "$c" in
    lr1110|lr1120|lr1121|lr2021|lr2022|lr2012|sx1261|sx1262|sx1268) echo "$c" ;;
    *) die "unknown CHIP '$1' (expected e.g. lr2012, lr2021, lr1121)" ;;
  esac
}

normalize_example() {
  local e="${1//-/_}"
  e="${e,,}"
  case "$e" in
    ping_pong|pong) echo "ping_pong" ;;
    cad) echo "cad" ;;
    *) echo "$e" ;;
  esac
}

ensure_toolchain() {
  if [[ -n "${ARM_GNU_BIN:-}" && -d "${ARM_GNU_BIN}" ]]; then
    export PATH="${ARM_GNU_BIN%/}/:${PATH}"
  fi
  command -v arm-none-eabi-gcc >/dev/null 2>&1 || die "arm-none-eabi-gcc not in PATH; install gcc-arm-none-eabi or set ARM_GNU_BIN to the toolchain bin directory"
}

run_cmake_configure() {
  local chip="$1"
  local gen="${CMAKE_GENERATOR:-Ninja}"
  ensure_toolchain
  CMAKE_BIN="${CMAKE_BIN:-cmake}"
  command -v "$CMAKE_BIN" >/dev/null 2>&1 || die "CMake not found; install CMake 3.25 or newer or set CMAKE_BIN"
  case "$gen" in
    Ninja) command -v ninja >/dev/null 2>&1 || die "ninja not in PATH (install ninja-build or set CMAKE_GENERATOR=Unix Makefiles)" ;;
  esac

  local -a legacy_args=()
  if [[ "$chip" =~ ^lr20(12|21|22)$ ]]; then
    # LR2012 EVK / XIAO uses DIO8 as IRQ, while the legacy LR2021 shield uses
    # DIO9.  The BSP now routes IRQ to both pins, so either value works; keep
    # the default that matches the board family.
    local legacy_default="ON"
    [[ "$chip" == "lr2012" ]] && legacy_default="OFF"
    legacy_args+=( -DLEGACY_EVK_LR20XX="${LEGACY_EVK_LR20XX:-$legacy_default}" )
  else
    legacy_args+=( -DLEGACY_EVK_LR20XX=OFF )
  fi

  local -a app_args=()
  # Always pass the role so an old cache in a reused BUILD_DIR cannot
  # silently turn a master build into a slave build.
  app_args+=( -DPING_PONG_START_AS_SLAVE="${PING_PONG_START_AS_SLAVE:-OFF}" )
  if [[ -n "${SLAVE_PROCESSING_TIME_MS:-}" ]]; then
    app_args+=( -DSLAVE_PROCESSING_TIME_MS="${SLAVE_PROCESSING_TIME_MS}" )
  fi

  "$CMAKE_BIN" -S "${EXAMPLES_SRC}" -B "${BUILD_DIR}" \
    -G "$gen" \
    -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE}" \
    -DBOARD="${BOARD}" \
    -DRAC_RADIO="${chip}" \
    "${legacy_args[@]}" \
    "${app_args[@]}"
}

# First argument to add_example( ) in examples/CMakeLists.txt = Ninja target name.
list_add_example_targets() {
  local f="${EXAMPLES_SRC}/CMakeLists.txt"
  [[ -f "$f" ]] || return 1
  grep -E '^[[:space:]]*add_example\(' "$f" \
    | sed -E 's/^[[:space:]]*add_example\([[:space:]]*([A-Za-z0-9_]+).*/\1/' \
    | sort -u
}

print_examples_list() {
  local targets
  targets="$(list_add_example_targets || true)"
  if [[ ! -f "${EXAMPLES_SRC}/main_examples/axk_cmd_example/main_axk_cmd.c" ]]; then
    targets="$(printf '%s\n' "$targets" | grep -v '^axk_cmd_test$' || true)"
  fi
  if [[ -z "$targets" ]]; then
    targets="(none found — check ${EXAMPLES_SRC}/CMakeLists.txt)"
  fi

  cat <<EOF
Where to find cmake --build … --target <name>:
  • Source: examples/CMakeLists.txt — add_executable(…) / add_example( <name>, … ) / add_custom_target(…).
  • After configure: cmake --build build --target help   (Ninja lists all targets).

Example app targets from add_example() in this tree:
$(sed 's/^/  /' <<<"$targets")

Combine each CHIP (RAC_RADIO) with each EXAMPLE above, e.g.:
  ./build.sh lr2012 ping_pong    ./build.sh lr2021 cad

LR20xx: lr2021/lr2022 default to -DLEGACY_EVK_LR20XX=ON (legacy shield),
         lr2012 defaults to OFF (LR2012 EVK/XIAO, DIO8 IRQ).
         The BSP routes the IRQ to both DIO8 and DIO9, so either value works
         at runtime; override with LEGACY_EVK_LR20XX=ON/OFF if needed.

BOARD=${BOARD}  BUILD_DIR=${BUILD_DIR}
Supported RAC_RADIO: lr1110 lr1120 lr1121 lr2021 lr2022 lr2012 sx1261 sx1262 sx1268
EOF
}

flash_usage() {
  cat <<'EOF'
Usage:
  ./build.sh flash <FIRMWARE.bin> [ADDRESS] [--stlink <INDEX|SERIAL>]

Flash a raw .bin with:
  st-flash --connect-under-reset [--serial SERIAL] write FIRMWARE.bin ADDRESS

Arguments:
  FIRMWARE.bin        Image to flash, e.g. build-manager/ping_pong.bin
  ADDRESS             Flash address, default: 0x08000000
  --stlink INDEX      Select the Nth ST-LINK from "build.sh devices stlink"
  --stlink SERIAL     Select an ST-LINK by its full serial number
  -s INDEX|SERIAL     Short form of --stlink

Query the mapped probes first:
  ./build.sh devices stlink
  ./build.sh flash build-manager/ping_pong.bin --stlink 1
EOF
}

list_devices() {
  command -v python3 >/dev/null 2>&1 || die "python3 not found; install python3 (and python3-serial for UART details)"
  exec python3 "${SCRIPT_DIR}/tools/wsl_devices.py" "$@"
}

stlink_serial_for() {
  local selector="$1"
  # A short decimal value is an index from "build.sh devices stlink";
  # anything else is treated as a full ST-LINK serial number.
  if [[ "$selector" =~ ^[0-9]{1,3}$ ]]; then
    python3 "${SCRIPT_DIR}/tools/wsl_devices.py" stlink --index "$selector" --serial-only
  else
    printf '%s\n' "$selector"
  fi
}

flash_image() {
  local image=""
  local address="0x08000000"
  local stlink=""
  local address_set=0
  local -a positional=()

  while [[ $# -gt 0 ]]; do
    case "$1" in
      -h|--help)
        flash_usage
        return 0
        ;;
      --stlink|-s)
        [[ $# -ge 2 ]] || die "$1 requires an index or serial number"
        stlink="$2"
        shift 2
        ;;
      --stlink=*)
        stlink="${1#*=}"
        shift
        ;;
      --address|--addr)
        [[ $# -ge 2 ]] || die "$1 requires an address"
        address="$2"
        address_set=1
        shift 2
        ;;
      --address=*|--addr=*)
        address="${1#*=}"
        address_set=1
        shift
        ;;
      --)
        shift
        positional+=("$@")
        break
        ;;
      -*)
        die "unknown flash option '$1' (try ./build.sh flash --help)"
        ;;
      *)
        positional+=("$1")
        shift
        ;;
    esac
  done

  [[ ${#positional[@]} -ge 1 && ${#positional[@]} -le 2 ]] || {
    flash_usage >&2
    die "expected FIRMWARE.bin and an optional ADDRESS"
  }
  image="${positional[0]}"
  if [[ ${#positional[@]} -eq 2 ]]; then
    [[ "$address_set" -eq 0 ]] || die "address specified both positionally and with --address"
    address="${positional[1]}"
  fi

  [[ -n "$image" ]] || die "firmware image path is empty"
  [[ -f "$image" ]] || die "firmware image not found: $image"
  [[ -s "$image" ]] || die "firmware image is empty: $image"
  [[ "$address" =~ ^0[xX][0-9A-Fa-f]+$ ]] || die "invalid flash address '$address' (expected e.g. 0x08000000)"
  [[ -z "$stlink" || ! "$stlink" =~ ^[[:space:]]*$ ]] || die "--stlink value is empty"

  local serial=""
  if [[ -n "$stlink" ]]; then
    serial="$(stlink_serial_for "$stlink")" || {
      die "cannot resolve ST-LINK '$stlink'; run ./build.sh devices stlink"
    }
    [[ -n "$serial" ]] || die "empty serial number for ST-LINK '$stlink'"
  fi

  local stflash="${ST_FLASH_BIN:-st-flash}"
  command -v "$stflash" >/dev/null 2>&1 || die "st-flash not found; install stlink-tools or set ST_FLASH_BIN"

  local -a command=(--connect-under-reset)
  [[ -n "$serial" ]] && command+=(--serial "$serial")
  command+=(write "$image" "$address")

  printf 'Running:'
  printf ' %q' "$stflash" "${command[@]}"
  printf '\n'
  "$stflash" "${command[@]}"
}

main() {
  if [[ $# -lt 1 ]]; then
    usage
    exit 1
  fi

  if [[ "$1" == "-h" || "$1" == "--help" ]]; then
    usage
    exit 0
  fi

  if [[ "$1" == "devices" || "$1" == "list-devices" ]]; then
    shift
    prepare_stlink_runtime
    list_devices "$@"
  fi

  if [[ "$1" == "flash" ]]; then
    shift
    prepare_stlink_runtime
    flash_image "$@"
    exit $?
  fi

  if [[ "$1" == "examples-list" ]]; then
    print_examples_list
    exit 0
  fi

  [[ $# -ge 2 ]] || { usage; exit 1; }

  local chip example
  chip="$(normalize_chip "$1")"
  example="$(normalize_example "$2")"

  run_cmake_configure "$chip"
  "${CMAKE_BIN:-cmake}" --build "${BUILD_DIR}" --target "${example}"
  echo ""
  echo "Built target '${example}' -> ${BUILD_DIR}/${example}.bin ${BUILD_DIR}/${example}.hex"
}

main "$@"
