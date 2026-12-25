#!/usr/bin/env bash
set -euo pipefail

# Run K3x Virtual Platform — Option B (Out-of-Process libsystemctlm-soc Remote-Port + AP & RT24)
# Must execute inside the k3x-vp-env container (via ./scripts/podman_exec.sh).

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
ARTIFACTS_DIR="${K3X_ARTIFACTS_DIR:-${REPO_ROOT}/build/artifacts}"
TIMEOUT_SEC=60
HEADLESS=0
AP_WORKLOAD="${ARTIFACTS_DIR}/zephyr_ap.elf"
RT_WORKLOAD="${ARTIFACTS_DIR}/zephyr_rt24.elf"

while [[ $# -gt 0 ]]; do
  case "$1" in
    --headless) HEADLESS=1; shift ;;
    --timeout) TIMEOUT_SEC="$2"; shift 2 ;;
    --ap-workload) AP_WORKLOAD="$2"; shift 2 ;;
    --rt-workload) RT_WORKLOAD="$2"; shift 2 ;;
    *) shift ;;
  esac
done

VP_BIN="${REPO_ROOT}/build/option-b-rp/k3x_vp"
if [[ ! -x "${VP_BIN}" ]]; then
  cmake --preset option-b-rp
  cmake --build --preset option-b-rp
fi

echo "[option-b] 1/3 Running SystemC/VCML Option B Remote-Port Bridge..."
timeout "${TIMEOUT_SEC}" "${VP_BIN}" -f "${REPO_ROOT}/configs/k3x_option_b.cfg"

QEMU_BIN="${QEMU_RP_HOME:-/opt/k3x-sdk/qemu-rp}/bin/qemu-system-riscv64"
echo "[option-b] 2/3 Running QEMU AP (6 cores) with ${AP_WORKLOAD}..."
timeout "${TIMEOUT_SEC}" "${QEMU_BIN}" \
  -M virt -smp 6 -m 256M -nographic -bios none \
  -kernel "${AP_WORKLOAD}"

echo "[option-b] 3/3 Running QEMU RT24 (1 core Always-On) with ${RT_WORKLOAD}..."
timeout "${TIMEOUT_SEC}" "${QEMU_BIN}" \
  -M virt -smp 1 -m 256M -nographic -bios none \
  -kernel "${RT_WORKLOAD}"
