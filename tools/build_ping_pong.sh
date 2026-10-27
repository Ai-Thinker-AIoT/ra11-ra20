#!/usr/bin/env bash
set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
temp_root="$(mktemp -d "${TMPDIR:-/tmp}/ra11-ra20-build.XXXXXX")"
temp_repo="${temp_root}/repo"
build_dir="${temp_root}/build"
build_log="${temp_root}/build.log"

cleanup() {
    rm -rf -- "$temp_root"
}
trap cleanup EXIT HUP INT TERM

cmake_bin="${CMAKE_BIN:-cmake}"
for command in "$cmake_bin" ninja arm-none-eabi-gcc arm-none-eabi-size arm-none-eabi-readelf sha256sum tar; do
    if ! command -v "$command" >/dev/null 2>&1; then
        echo "ERROR: required command not found: $command" >&2
        exit 2
    fi
done

mkdir -p "$temp_repo"
(cd "$repo_root" && tar --exclude=.git --exclude=build --exclude=build-local \
    --exclude=build-master --exclude=build-slave -cf - .) | (cd "$temp_repo" && tar -xf -)

echo "CMAKE_VERSION=$($cmake_bin --version | head -n1)"
echo "COMPILER_VERSION=$(arm-none-eabi-gcc --version | head -n1)"
radio="${RADIO:-lr1121}"
echo "RADIO=${radio}"

if ! BUILD_DIR="$build_dir" BOARD=STM32F103CB CMAKE_BIN="$cmake_bin" \
    "$temp_repo/build.sh" "$radio" ping_pong 2>&1 | tee "$build_log"; then
    echo "ERROR: ping_pong firmware build failed" >&2
    exit 1
fi

warning_count="$(grep -c "warning:" "$build_log" || true)"
error_count="$(grep -c "error:" "$build_log" || true)"
echo "BUILD_RESULT warnings=$warning_count errors=$error_count"
[[ "$error_count" -eq 0 ]]

elf="$build_dir/ping_pong"
for artifact in "$elf" "$build_dir/ping_pong.bin" "$build_dir/ping_pong.hex" "$build_dir/output.map"; do
    if [[ ! -s "$artifact" ]]; then
        echo "ERROR: missing or empty artifact: $artifact" >&2
        exit 1
    fi
done

arm-none-eabi-size "$elf"
arm-none-eabi-readelf -h "$elf" | grep -E "Class:|Machine:|Entry point address:"
sha256sum "$elf" "$build_dir/ping_pong.bin" "$build_dir/ping_pong.hex"
