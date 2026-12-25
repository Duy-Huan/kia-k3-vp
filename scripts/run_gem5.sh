#!/usr/bin/env bash
set -euo pipefail

# Run K3x Virtual Platform — gem5 Pre-RTL Architecture Evaluation Host
# Supports BOTH cache coherency options via --option:
#   --option classic : CoherentXBar + MOESI snooping L1/L2 caches
#   --option ruby    : Ruby MESI_Three_Level directory-based cache coherence
#   --option both    : Run both classic and ruby and generate comparison report

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
OPTION="classic"
WORKLOAD="${REPO_ROOT}/build/artifacts/k3x_smoke.elf"
X100_CORES=2
A100_CORES=4

while [[ $# -gt 0 ]]; do
  case "$1" in
    --option) OPTION="$2"; shift 2 ;;
    --workload) WORKLOAD="$2"; shift 2 ;;
    --x100-cores) X100_CORES="$2"; shift 2 ;;
    --a100-cores) A100_CORES="$2"; shift 2 ;;
    -h|--help)
      echo "Usage: $0 --option <classic|ruby|both> [--workload <elf>] [--x100-cores N] [--a100-cores N]"
      exit 0
      ;;
    *) echo "[run_gem5] Unknown argument: $1" >&2; exit 2 ;;
  esac
done

GEM5_BIN="${GEM5_HOME:-/opt/k3x-sdk/gem5}/bin/gem5.opt"
VP_BIN="${REPO_ROOT}/build/gem5-tlm/k3x_vp"

if [[ ! -x "${VP_BIN}" ]]; then
  cmake --preset gem5-tlm
  cmake --build --preset gem5-tlm
fi

run_one() {
  local mode="$1"
  local m5dir="${REPO_ROOT}/build/m5out/${mode}"
  mkdir -p "${m5dir}" "${REPO_ROOT}/build/reports/raw"

  echo "[run_gem5] === Stage A: SystemC/VCML Gem5ToTlmBridge64 verification (${mode}) ==="
  "${VP_BIN}" -f "${REPO_ROOT}/configs/k3x_gem5.cfg" \
    -c "k3x.ap_clusters.coherence_option=${mode}"

  echo "[run_gem5] === Stage B: gem5 RISC-V64 Simulation (--option ${mode}) ==="
  "${GEM5_BIN}" --outdir="${m5dir}" \
    "${REPO_ROOT}/configs/gem5/k3x_gem5_config.py" \
    --option "${mode}" \
    --binary "${WORKLOAD}" \
    --x100-cores "${X100_CORES}" \
    --a100-cores "${A100_CORES}"

  echo "[run_gem5] === Stage C: Analyzing stats.txt -> build/reports/cpu/ ==="
  python3 "${REPO_ROOT}/scripts/analyze_gem5_stats.py" \
    --stats "${m5dir}/stats.txt" \
    --option "${mode}" \
    --workload "$(basename "${WORKLOAD}")" \
    --bounds "${REPO_ROOT}/configs/gem5/gem5_regression_bounds.json" \
    --out-json "${REPO_ROOT}/build/reports/raw/gem5_${mode}.json"
}

case "${OPTION}" in
  classic|ruby)
    run_one "${OPTION}"
    ;;
  both)
    run_one classic
    run_one ruby
    ;;
  *)
    echo "[run_gem5] ERROR: --option must be classic, ruby, or both (got: ${OPTION})" >&2
    exit 2
    ;;
esac

python3 "${REPO_ROOT}/scripts/gen_reports.py"
echo "[run_gem5] Reports ready in ${REPO_ROOT}/build/reports/cpu/"
