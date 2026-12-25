#!/usr/bin/env bash
set -euo pipefail

# Repository Hygiene Gate:
# 1. Verify golden_spec/ SHA256 immutability
# 2. Ensure no tracked files > 2 MB
# 3. Ensure no forbidden binaries or build/ artifacts are tracked in Git
# 4. Ensure no #ifdef CPU backend selection inside platform/soc/k3x_soc.cpp

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "${REPO_ROOT}"

EXPECTED_GOLDEN_SHA="b9d5b9486bf89918e1e8eb750f5da390965b966832ef30adc406b0d815f28aed"
GOLDEN_FILE="golden_spec/k3x_systemc_vcml_qemu_architecture.html"

echo "[hygiene] Checking golden_spec immutability..."
if [[ ! -f "${GOLDEN_FILE}" ]]; then
  echo "[hygiene] ERROR: Missing ${GOLDEN_FILE}" >&2
  exit 1
fi
ACTUAL_SHA="$(sha256sum "${GOLDEN_FILE}" | awk '{print $1}')"
if [[ "${ACTUAL_SHA}" != "${EXPECTED_GOLDEN_SHA}" ]]; then
  echo "[hygiene] ERROR: ${GOLDEN_FILE} SHA256 mismatch!" >&2
  echo "  Expected: ${EXPECTED_GOLDEN_SHA}" >&2
  echo "  Actual:   ${ACTUAL_SHA}" >&2
  exit 1
fi

echo "[hygiene] Checking tracked files for size (>2MB), forbidden binaries, and build/ leakage..."
MAX_BYTES=$((2 * 1024 * 1024))
FAIL=0

check_file() {
  local f="$1"
  if [[ "${f}" == build/* || "${f}" == release/* || "${f}" == m5out/* ]]; then
    echo "[hygiene] ERROR: Build/output path tracked in Git: ${f}" >&2
    FAIL=1
  fi
  case "${f}" in
    *.img|*.qcow2|*.bin|*.elf|*.dtb|*.o|*.so|*.so.*|*.a|*.tar|*.tar.*|*.zst|*.zip)
      echo "[hygiene] ERROR: Forbidden binary tracked in Git: ${f}" >&2
      FAIL=1
      ;;
  esac
  if [[ -f "${f}" ]]; then
    SZ="$(wc -c < "${f}")"
    if (( SZ > MAX_BYTES )); then
      echo "[hygiene] ERROR: File exceeds 2MB limit (${SZ} bytes): ${f}" >&2
      FAIL=1
    fi
  fi
}

if git rev-parse --is-inside-work-tree >/dev/null 2>&1; then
  while IFS= read -r -d '' f; do
    check_file "${f}"
  done < <(git ls-files -z)
else
  while IFS= read -r -d '' f; do
    f="${f#./}"
    check_file "${f}"
  done < <(find . -path './.git' -prune -o -path './build' -prune -o -type f -print0)
fi

if [[ -f "platform/soc/k3x_soc.cpp" ]]; then
  if grep -Eq '#\s*(if|ifdef|ifndef).*K3X_CPU_BACKEND|OCX|REMOTE_PORT|GEM5' platform/soc/k3x_soc.cpp; then
    echo "[hygiene] ERROR: Forbidden backend #ifdef found in platform/soc/k3x_soc.cpp!" >&2
    FAIL=1
  fi
fi

if [[ "${FAIL}" -ne 0 ]]; then
  exit 1
fi

echo "[hygiene] PASS: Repository hygiene & golden_spec integrity verified."
