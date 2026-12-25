#!/usr/bin/env bash
set -euo pipefail

# Enforces Rule 4: 100.0% Line Coverage AND 100.0% Function Coverage on platform/ & hosts/stub_host/.
# Must execute inside the k3x-vp-env container.

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
MIN_LINE=100
MIN_FUNC=100

while [[ $# -gt 0 ]]; do
  case "$1" in
    --min-line) MIN_LINE="$2"; shift 2 ;;
    --min-func) MIN_FUNC="$2"; shift 2 ;;
    *) shift ;;
  esac
done

cd "${REPO_ROOT}"
RAW_DIR="${REPO_ROOT}/build/reports/raw"
GTEST_DIR="${RAW_DIR}/gtest"
mkdir -p "${RAW_DIR}" "${GTEST_DIR}" "${REPO_ROOT}/build/reports/system"

echo "[coverage] 1/4 Configuring & building coverage preset (build/coverage/)..."
cmake --preset coverage
cmake --build --preset coverage

# Clear stale gcda counters before clean run
find "${REPO_ROOT}/build/coverage" -name '*.gcda' -delete

echo "[coverage] 2/4 Running all Unit, Subsystem, System & Regression tests with JSON output..."
for bin in "${REPO_ROOT}"/build/coverage/verify/*; do
  if [[ -f "${bin}" && -x "${bin}" ]]; then
    name="$(basename "${bin}")"
    echo "  -> Running ${name}"
    "${bin}" --gtest_output="json:${GTEST_DIR}/${name}.json"
  fi
done

echo "[coverage] 3/4 Measuring gcovr Line & Function coverage (Required: >=${MIN_LINE}% Line, >=${MIN_FUNC}% Function)..."
gcovr \
  --root "${REPO_ROOT}" \
  "${REPO_ROOT}/build/coverage" \
  --filter "${REPO_ROOT}/platform/peripherals/" \
  --filter "${REPO_ROOT}/platform/subsystems/" \
  --filter "${REPO_ROOT}/platform/soc/k3x_soc" \
  --filter "${REPO_ROOT}/hosts/stub_host/" \
  --exclude-unreachable-branches \
  --exclude-throw-branches \
  --print-summary \
  --txt \
  --json "${RAW_DIR}/coverage.json" \
  --xml "${REPO_ROOT}/build/reports/system/coverage.xml" \
  --fail-under-line "${MIN_LINE}" \
  --fail-under-function "${MIN_FUNC}"

echo "[coverage] 4/4 Generating hierarchical .md + .html reports in build/reports/..."
python3 "${REPO_ROOT}/scripts/gen_reports.py"
echo "[coverage] PASS: Achieved ${MIN_LINE}% Line & ${MIN_FUNC}% Function coverage!"
