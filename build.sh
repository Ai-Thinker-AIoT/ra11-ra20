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

usage() {
  cat <<'EOF'
Usage:
  ./build.sh examples-list
      Print all chip + example pairs supported by this script (CMake targets).

  ./build.sh <CHIP> <EXAMPLE>
      Configure (if needed) and build one firmware.
      CHIP:    radio from README / CMake -RAC_RADIO= (e.g. lr1121, lr2021, lr1110, …)
      EXAMPLE: CMake target name (e.g. ping_pong, cad)

Environment (optional):
  BOARD               Default: STM32F103CB
  CMAKE_BUILD_TYPE    Default: MinSizeRel
  CMAKE_GENERATOR     Default: Ninja
  CMAKE_BIN           CMake executable. Default: cmake
  ARM_GNU_BIN         Directory containing arm-none-eabi-gcc (prepended to PATH)

Where to find all Ninja/CMake targets:
  - Source of truth: examples/CMakeLists.txt — search for add_executable(,
    add_example(, and add_custom_target(.
  - After configuring: cmake --build build --target help   (Ninja lists targets)

EOF
}

normalize_chip() {
  local c="${1,,}"
  case "$c" in
    lr1110|lr1120|lr1121|lr2021|lr2022|sx1261|sx1262|sx1268) echo "$c" ;;
    *) die "unknown CHIP '$1' (expected e.g. lr1121, lr2021)" ;;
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
  if [[ "$chip" =~ ^lr20(21|22)$ ]]; then
    legacy_args+=( -DLEGACY_EVK_LR20XX="${LEGACY_EVK_LR20XX:-ON}" )
  else
    legacy_args+=( -DLEGACY_EVK_LR20XX=OFF )
  fi

  "$CMAKE_BIN" -S "${EXAMPLES_SRC}" -B "${BUILD_DIR}" \
    -G "$gen" \
    -DCMAKE_BUILD_TYPE="${CMAKE_BUILD_TYPE}" \
    -DBOARD="${BOARD}" \
    -DRAC_RADIO="${chip}" \
    "${legacy_args[@]}"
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
  ./build.sh lr1121 ping_pong    ./build.sh lr2021 cad

LR20xx (lr2021, lr2022): uses -DLEGACY_EVK_LR20XX=ON by default (override with LEGACY_EVK_LR20XX=OFF).

BOARD=${BOARD}  BUILD_DIR=${BUILD_DIR}
Supported RAC_RADIO: lr1110 lr1120 lr1121 lr2021 lr2022 sx1261 sx1262 sx1268
EOF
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
