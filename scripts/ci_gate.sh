#!/usr/bin/env bash
set -euo pipefail

# K3x Virtual Platform — 6-Stage Sequential CI/CD Gate
# Automatically delegates through ./scripts/podman_exec.sh when invoked from Host
# (Zero Host Pollution + podman-mnt support).

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
STAGE="all"

while [[ $# -gt 0 ]]; do
  case "$1" in
    --stage) STAGE="$2"; shift 2 ;;
    --all) STAGE="all"; shift ;;
    -h|--help)
      echo "Usage: $0 [--all | --stage <hygiene|unit|subsystem-system|regression-coverage|dual-smoke|integration>]"
      exit 0
      ;;
    *) echo "[ci_gate] Unknown option: $1" >&2; exit 2 ;;
  esac
done

# Detect if running on Host vs inside container (/opt/k3x-sdk exists only inside container)
if [[ ! -d /opt/k3x-sdk ]]; then
  exec "${REPO_ROOT}/scripts/podman_exec.sh" ./scripts/ci_gate.sh --stage "${STAGE}"
fi

cd "${REPO_ROOT}"

run_hygiene() {
  echo "=== [Gate 1/6] Hygiene, Specs, Docs Sync, Format & Static Analysis ==="
  ./scripts/check_hygiene.sh
  python3 -c "import yaml, json, glob; \
    yaml.safe_load(open('specs/memory_map.yaml')); \
    yaml.safe_load(open('specs/irq_routing.yaml')); \
    [yaml.safe_load(open(p)) for p in glob.glob('specs/registers/*.yaml')]; \
    json.load(open('artifacts.lock.json')); \
    json.load(open('configs/gem5/gem5_regression_bounds.json')); \
    print('[hygiene] All YAML & JSON specs valid.')"
  python3 ./scripts/gen_specs.py
  python3 ./scripts/gen_docs.py
  find platform hosts verify -type f \( -name '*.h' -o -name '*.cpp' \) \
    -exec clang-format --dry-run --Werror {} +
  cppcheck --enable=warning,performance,portability --error-exitcode=1 \
    --suppress=missingIncludeSystem --suppress=unusedFunction --suppress=unmatchedSuppression \
    -I platform -I hosts/include -I build/generated \
    platform/peripherals platform/subsystems platform/soc hosts/stub_host
}

run_unit() {
  echo "=== [Gate 2/6] Tier 1: Unit Tests (per IP, ASan + UBSan) ==="
  cmake --preset unit-test
  cmake --build --preset unit-test
  ctest --preset unit-test --output-on-failure
}

run_subsystem_system() {
  echo "=== [Gate 3/6] Tier 2 & 3: Subsystem -> System Tests (ASan + UBSan) ==="
  cmake --preset subsystem-test
  cmake --build --preset subsystem-test
  ctest --preset subsystem-test --output-on-failure
  cmake --preset system-test
  cmake --build --preset system-test
  ctest --preset system-test --output-on-failure
}

run_regression_coverage() {
  echo "=== [Gate 4/6] Regression Suite & 100% Line/Function Coverage Gate ==="
  ./verify/scripts/run_coverage.sh --min-line 100 --min-func 100
}

run_dual_smoke() {
  echo "=== [Gate 5/6] Self-Generated Artifacts + Dual-Backend & gem5 Build ==="
  ./scripts/build_test_artifacts.sh
  cmake --preset option-a-ocx && cmake --build --preset option-a-ocx
  cmake --preset option-b-rp  && cmake --build --preset option-b-rp
  cmake --preset gem5-tlm     && cmake --build --preset gem5-tlm
}

run_integration() {
  echo "=== [Gate 6/6] Tier 4: Integration (QEMU Option A/B + ZephyrOS + gem5 classic & ruby) ==="
  python3 ./verify/integration/run_integration.py
  python3 ./scripts/gen_reports.py
}

case "${STAGE}" in
  hygiene) run_hygiene ;;
  unit) run_unit ;;
  subsystem-system) run_subsystem_system ;;
  regression-coverage) run_regression_coverage ;;
  dual-smoke) run_dual_smoke ;;
  integration) run_integration ;;
  all)
    run_hygiene
    run_unit
    run_subsystem_system
    run_regression_coverage
    run_dual_smoke
    run_integration
    echo "========================================================================"
    echo "  ALL 6 CI/CD GATES PASSED (100% Coverage + Regression + QEMU + gem5)!"
    echo "  Reports: build/reports/index.html & build/reports/index.md"
    echo "========================================================================"
    ;;
  *)
    echo "[ci_gate] Invalid stage: ${STAGE}" >&2
    exit 2
    ;;
esac
