#!/usr/bin/env bash
set -euo pipefail

# Master Regression Script (Rule 2 & Rule 4):
# Runs Unit (per IP) -> Subsystem -> System -> Regression + 100% Coverage -> Integration (QEMU + gem5 + ZephyrOS)
# Prints full summary and generates hierarchical .md + .html reports in build/reports/.

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/../.." && pwd)"
SKIP_INTEGRATION=0

while [[ $# -gt 0 ]]; do
  case "$1" in
    --fast) SKIP_INTEGRATION=1; shift ;;
    *) shift ;;
  esac
done

cd "${REPO_ROOT}"

echo "========================================================================"
echo "  K3x VP MASTER REGRESSION SUITE (Unit -> Subsystem -> System -> Cov -> Integration)"
echo "========================================================================"

echo "[regression] Tier 1: Unit Tests (ASan + UBSan)..."
cmake --preset unit-test
cmake --build --preset unit-test
ctest --preset unit-test --output-on-failure

echo "[regression] Tier 2: Subsystem Tests (ASan + UBSan)..."
cmake --preset subsystem-test
cmake --build --preset subsystem-test
ctest --preset subsystem-test --output-on-failure

echo "[regression] Tier 3: System Tests (ASan + UBSan)..."
cmake --preset system-test
cmake --build --preset system-test
ctest --preset system-test --output-on-failure

echo "[regression] Coverage Gate: Regression + 100% Line & Function Coverage..."
"${REPO_ROOT}/verify/scripts/run_coverage.sh" --min-line 100 --min-func 100

if [[ "${SKIP_INTEGRATION}" -eq 0 ]]; then
  echo "[regression] Tier 4: Integration Tests (QEMU Option A/B + ZephyrOS + gem5 classic & ruby)..."
  python3 "${REPO_ROOT}/verify/integration/run_integration.py"
fi

python3 "${REPO_ROOT}/scripts/gen_reports.py"

echo "========================================================================"
echo "  REGRESSION REPORT SUMMARY (build/reports/system/regression_summary.md)"
echo "========================================================================"
cat "${REPO_ROOT}/build/reports/system/regression_summary.md"
