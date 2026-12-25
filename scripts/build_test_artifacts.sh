#!/usr/bin/env bash
set -euo pipefail

# Self-generates ALL firmware, Device Tree, ZephyrOS (AP & RT24), and synthetic
# storage artifacts inside build/artifacts/ (gitignored) inside the k3x-vp-env container.

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OUT_DIR="${REPO_ROOT}/build/artifacts"
mkdir -p "${OUT_DIR}"

CC="${RISCV_CC:-riscv64-zephyr-elf-gcc}"
OBJCOPY="${RISCV_OBJCOPY:-riscv64-zephyr-elf-objcopy}"

echo "[artifacts] 1/6 Building BootROM stub -> ${OUT_DIR}/bootrom.bin"
"${CC}" -march=rv64gc -mabi=lp64d -nostdlib -static -Wl,-Ttext=0x0 \
    "${REPO_ROOT}/sw/bootrom/bootrom.S" -o "${OUT_DIR}/bootrom.elf"
"${OBJCOPY}" -O binary "${OUT_DIR}/bootrom.elf" "${OUT_DIR}/bootrom.bin"
truncate -s 131072 "${OUT_DIR}/bootrom.bin"
rm -f "${OUT_DIR}/bootrom.elf"

echo "[artifacts] 2/6 Building cross-backend bare-metal smoke & gem5 arch benchmark -> ${OUT_DIR}/k3x_smoke.elf"
"${CC}" -march=rv64gc -mabi=lp64d -O2 -nostdlib -static \
    "${REPO_ROOT}/sw/smoke/k3x_smoke.c" -o "${OUT_DIR}/k3x_smoke.elf"

echo "[artifacts] 3/6 Building QEMU system-mode bare-metal smoke -> ${OUT_DIR}/k3x_sys_smoke.elf"
"${CC}" -march=rv64gc -mabi=lp64d -mcmodel=medany -O2 -nostdlib -static \
    -T "${REPO_ROOT}/sw/smoke/k3x_sys.ld" \
    "${REPO_ROOT}/sw/smoke/crt0_sys.S" "${REPO_ROOT}/sw/smoke/k3x_sys_smoke.c" \
    -o "${OUT_DIR}/k3x_sys_smoke.elf"

echo "[artifacts] 4/6 Compiling Device Tree -> ${OUT_DIR}/k3x-vp.dtb"
dtc -I dts -O dtb -o "${OUT_DIR}/k3x-vp.dtb" "${REPO_ROOT}/sw/dts/k3x-vp.dts"

echo "[artifacts] 5/6 Building ZephyrOS SW/HW Co-Design firmware (AP & RT24)..."
ZEPHYR_APP="${REPO_ROOT}/sw/zephyr/apps/k3x_codesign"
ZEPHYR_CACHE="${REPO_ROOT}/build/zephyr_cache"
mkdir -p "${ZEPHYR_CACHE}"
rm -rf "${REPO_ROOT}/build/zephyr_ap" "${REPO_ROOT}/build/zephyr_rt24"
cmake -S "${ZEPHYR_APP}" -B "${REPO_ROOT}/build/zephyr_ap" -G Ninja \
    -DBOARD=qemu_riscv64 \
    -DUSER_CACHE_DIR="${ZEPHYR_CACHE}" \
    -DBUILD_VERSION=1.0.0 \
    -DZEPHYR_MODULES="/opt/k3x-sdk/zephyr-ws/modules/lib/picolibc" \
    -DEXTRA_CFLAGS="-DK3X_DOMAIN_NAME=\\\"AP\\\""
cmake --build "${REPO_ROOT}/build/zephyr_ap"
cp "${REPO_ROOT}/build/zephyr_ap/zephyr/zephyr.elf" "${OUT_DIR}/zephyr_ap.elf"

cmake -S "${ZEPHYR_APP}" -B "${REPO_ROOT}/build/zephyr_rt24" -G Ninja \
    -DBOARD=qemu_riscv64 \
    -DUSER_CACHE_DIR="${ZEPHYR_CACHE}" \
    -DBUILD_VERSION=1.0.0 \
    -DZEPHYR_MODULES="/opt/k3x-sdk/zephyr-ws/modules/lib/picolibc" \
    -DEXTRA_CFLAGS="-DK3X_DOMAIN_NAME=\\\"RT24\\\""
cmake --build "${REPO_ROOT}/build/zephyr_rt24"
cp "${REPO_ROOT}/build/zephyr_rt24/zephyr/zephyr.elf" "${OUT_DIR}/zephyr_rt24.elf"

echo "[artifacts] 6/6 Creating synthetic storage/flash images & SHA256SUMS..."
dd if=/dev/zero of="${OUT_DIR}/emmc_test.img" bs=1M count=8 status=none
dd if=/dev/zero of="${OUT_DIR}/ufs_test.img"  bs=1M count=8 status=none
dd if=/dev/zero of="${OUT_DIR}/qspi_nor.bin"  bs=1M count=4 status=none

(cd "${OUT_DIR}" && sha256sum \
    bootrom.bin k3x_smoke.elf k3x_sys_smoke.elf k3x-vp.dtb \
    zephyr_ap.elf zephyr_rt24.elf emmc_test.img ufs_test.img qspi_nor.bin \
    > SHA256SUMS)

echo "[artifacts] Generated all test artifacts in ${OUT_DIR}:"
cat "${OUT_DIR}/SHA256SUMS"
