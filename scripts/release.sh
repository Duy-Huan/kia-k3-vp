#!/usr/bin/env bash
set -euo pipefail

# Semantic Versioning Release Script — FOR USE BY THE `main`-BRANCH RELEASE AGENT ONLY.
# Enforces: clean `main` branch synced with origin/main, full 6-gate CI pass inside Podman,
# updates VERSION & CHANGELOG.md, creates annotated tag vX.Y.Z, builds deployment bundle
# in release/k3x-vp-vX.Y.Z/ with SHA256SUMS.

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "${REPO_ROOT}"

if [[ $# -lt 1 ]]; then
  echo "Usage: $0 <vX.Y.Z|vX.Y.Z-rc.N> [--export-container]" >&2
  exit 2
fi

TAG="$1"
EXPORT_CONTAINER=0
if [[ "${2:-}" == "--export-container" ]]; then
  EXPORT_CONTAINER=1
fi

if [[ ! "${TAG}" =~ ^v[0-9]+\.[0-9]+\.[0-9]+(-rc\.[0-9]+)?$ ]]; then
  echo "[release] ERROR: Tag '${TAG}' does not follow SemVer (vMAJOR.MINOR.PATCH[-rc.N])." >&2
  exit 1
fi

BRANCH="$(git rev-parse --abbrev-ref HEAD)"
if [[ "${BRANCH}" != "main" ]]; then
  echo "[release] ERROR: Must run on 'main' branch (current: ${BRANCH})." >&2
  exit 1
fi

if [[ -n "$(git status --porcelain)" ]]; then
  echo "[release] ERROR: Working tree has uncommitted changes." >&2
  exit 1
fi

if git rev-parse "${TAG}" >/dev/null 2>&1; then
  echo "[release] ERROR: Tag '${TAG}' already exists." >&2
  exit 1
fi

git fetch origin main
LOCAL_SHA="$(git rev-parse HEAD)"
REMOTE_SHA="$(git rev-parse origin/main)"
if [[ "${LOCAL_SHA}" != "${REMOTE_SHA}" ]]; then
  echo "[release] ERROR: Local main (${LOCAL_SHA}) is not synced with origin/main (${REMOTE_SHA})." >&2
  exit 1
fi

echo "[release] Running full 6-gate CI verification inside Podman..."
./scripts/ci_gate.sh --all

VER_NUM="${TAG#v}"
echo "${VER_NUM}" > VERSION

PREV_TAG="$(git describe --tags --abbrev=0 2>/dev/null || true)"
RANGE="${PREV_TAG:+${PREV_TAG}..HEAD}"
RANGE="${RANGE:-HEAD}"
DATE_STR="$(date -u +%Y-%m-%d)"

TMP_LOG="$(mktemp)"
{
  echo "# Changelog"
  echo ""
  echo "## [${TAG}] - ${DATE_STR}"
  for t in feat fix perf refactor ci docs; do
    entries="$(git log "${RANGE}" --grep="^${t}" --pretty=format:"- %s (%h)" || true)"
    if [[ -n "${entries}" ]]; then
      echo ""
      echo "### ${t}"
      echo "${entries}"
    fi
  done
  echo ""
  tail -n +2 CHANGELOG.md
} > "${TMP_LOG}"
mv "${TMP_LOG}" CHANGELOG.md

git add VERSION CHANGELOG.md
git commit -m "chore(release): ${TAG}"
git tag -a "${TAG}" -m "K3x VP Release ${TAG}"

REL_DIR="${REPO_ROOT}/release/k3x-vp-${TAG}"
mkdir -p "${REL_DIR}/bin"
cp build/option-a-ocx/k3x_vp "${REL_DIR}/bin/k3x_vp_option_a"
cp build/option-b-rp/k3x_vp  "${REL_DIR}/bin/k3x_vp_option_b"
cp build/gem5-tlm/k3x_vp     "${REL_DIR}/bin/k3x_vp_gem5"
cp -a configs specs doc artifacts.lock.json "${REL_DIR}/"
cp -a scripts/run_option_a.sh scripts/run_option_b.sh scripts/run_gem5.sh scripts/analyze_gem5_stats.py "${REL_DIR}/"

if [[ "${EXPORT_CONTAINER}" -eq 1 ]]; then
  ./scripts/build_container.sh --tag "${TAG}" --export
  cp "${REPO_ROOT}/release/containers/k3x-vp-env-${TAG}.tar.zst"* "${REL_DIR}/"
fi

(cd "${REL_DIR}" && find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS)
echo "[release] Release ${TAG} ready at ${REL_DIR}"
echo "[release] Push to remote with: git push origin main --follow-tags"
