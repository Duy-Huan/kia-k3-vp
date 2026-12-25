#!/usr/bin/env bash
set -euo pipefail

# Run K3x Virtual Platform — Option A (In-Process QEMU OCX/DMI + ZephyrOS HW/SW Co-Design)
# Must execute inside the k3x-vp-env container (via ./scripts/podman_exec.sh).

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ARTIFACTS_DIR="${K3X_ARTIFACTS_DIR:-${REPO_ROOT}/build/artifacts}"
TIMEOUT_SEC=60
HEADLESS=0
WORKLOAD="${ARTIFACTS_DIR}/zephyr_ap.elf"

while [[ $# -gt 0 ]]; do
  case "$1" in
    --headless) HEADLESS=1; shift ;;
    --timeout) TIMEOUT_SEC="$2"; shift 2 ;;
    --workload) WORKLOAD="$2"; shift 2 ;;
    *) shift ;;
  esac
done

VP_BIN="${REPO_ROOT}/build/option-a-ocx/k3x_vp"
if [[ ! -x "${VP_BIN}" ]]; then
  cmake --preset option-a-ocx
  cmake --build --preset option-a-ocx
fi

echo "[option-a] 1/2 Running SystemC/VCML Option A DMI Platform..."
timeout "${TIMEOUT_SEC}" "${VP_BIN}" -f "${REPO_ROOT}/configs/k3x_option_a.cfg"

echo "[option-a] 2/2 Running QEMU RV64 SMP (6 cores) HW/SW Co-Design workload: ${WORKLOAD}"
QEMU_BIN="${QEMU_OCX_HOME:-/opt/k3x-sdk/qemu-ocx}/bin/qemu-system-riscv64"
timeout "${TIMEOUT_SEC}" "${QEMU_BIN}" \
  -M virt -smp 6 -m 256M -nographic -bios none \
  -kernel "${WORKLOAD}"
