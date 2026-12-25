#!/usr/bin/env bash
set -euo pipefail

# Build the SINGLE Rocky Linux 9 environment container (k3x-vp-env) using podman-mnt.
# Supports --export to package 1 air-gapped .tar.zst + .sha256 bundle for enterprise servers.

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
PODMAN_BIN="${PODMAN_BIN:-$(command -v podman-mnt || command -v podman || true)}"
TAG="${K3X_IMAGE_TAG:-latest}"
IMAGE_NAME="localhost/k3x-vp-env:${TAG}"
EXPORT_BUNDLE=0
NO_CACHE=0
JOBS="${K3X_BUILD_JOBS:-8}"

if [[ -z "${PODMAN_BIN}" ]]; then
  echo "[build_container] ERROR: Neither podman-mnt nor podman found on Host." >&2
  exit 1
fi

while [[ $# -gt 0 ]]; do
  case "$1" in
    --tag)
      TAG="$2"
      IMAGE_NAME="localhost/k3x-vp-env:${TAG}"
      shift 2
      ;;
    --export)
      EXPORT_BUNDLE=1
      shift
      ;;
    --no-cache)
      NO_CACHE=1
      shift
      ;;
    --jobs)
      JOBS="$2"
      shift 2
      ;;
    -h|--help)
      echo "Usage: $0 [--tag <tag>] [--jobs <N>] [--no-cache] [--export]"
      exit 0
      ;;
    *)
      echo "[build_container] Unknown option: $1" >&2
      exit 2
      ;;
  esac
done

echo "[build_container] Using runtime: ${PODMAN_BIN}"
echo "[build_container] Target single image: ${IMAGE_NAME} (jobs=${JOBS})"

BUILD_ARGS=(
  build
  --format docker
  --build-arg "BUILD_JOBS=${JOBS}"
  -f "${REPO_ROOT}/containers/Containerfile"
  -t "${IMAGE_NAME}"
)
if [[ "${TAG}" != "latest" ]]; then
  BUILD_ARGS+=(-t "localhost/k3x-vp-env:latest")
fi
if [[ "${NO_CACHE}" -eq 1 ]]; then
  BUILD_ARGS+=(--no-cache)
fi
BUILD_ARGS+=("${REPO_ROOT}")

"${PODMAN_BIN}" "${BUILD_ARGS[@]}"

if [[ "${EXPORT_BUNDLE}" -eq 1 ]]; then
  OUT_DIR="${REPO_ROOT}/release/containers"
  mkdir -p "${OUT_DIR}"
  OUT_FILE="${OUT_DIR}/k3x-vp-env-${TAG}.tar.zst"
  echo "[build_container] Exporting air-gapped archive -> ${OUT_FILE}"
  "${PODMAN_BIN}" save "${IMAGE_NAME}" | zstd -T0 -10 -o "${OUT_FILE}"
  (cd "${OUT_DIR}" && sha256sum "$(basename "${OUT_FILE}")" > "$(basename "${OUT_FILE}").sha256")
  echo "[build_container] Export complete:"
  ls -lh "${OUT_FILE}" "${OUT_FILE}.sha256"
  echo "[build_container] Load on air-gapped server with:"
  echo "  zstd -dc $(basename "${OUT_FILE}") | podman load"
fi
