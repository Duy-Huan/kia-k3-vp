#!/usr/bin/env bash
set -euo pipefail

# Single entry point to run ALL build/test/doc/sim commands inside the single Rocky Linux 9 container.
# Enforces Rule 0 (Zero Host Pollution) & prefers podman-mnt to avoid filling host root disk.

REPO_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
IMAGE_NAME="${K3X_CONTAINER_IMAGE:-localhost/k3x-vp-env:latest}"
PODMAN_BIN="${PODMAN_BIN:-$(command -v podman-mnt || command -v podman || true)}"

if [[ -z "${PODMAN_BIN}" ]]; then
  echo "[podman_exec] ERROR: Neither podman-mnt nor podman found on Host." >&2
  exit 1
fi

NET_FLAG="--network=none"
INTERACTIVE_FLAGS=()
EXTRA_ENV=()

while [[ $# -gt 0 ]]; do
  case "$1" in
    --net)
      NET_FLAG="--network=slirp4netns"
      shift
      ;;
    --it)
      INTERACTIVE_FLAGS=(-it)
      shift
      ;;
    -e|--env)
      EXTRA_ENV+=(-e "$2")
      shift 2
      ;;
    --)
      shift
      break
      ;;
    *)
      break
      ;;
  esac
done

if [[ $# -eq 0 ]]; then
  echo "Usage: $0 [--net] [--it] [-e KEY=VAL] <command...>" >&2
  exit 2
fi

MOUNTS=(-v "${REPO_ROOT}:/workspace:Z")
if [[ -n "${K3X_ARTIFACTS_DIR:-}" && -d "${K3X_ARTIFACTS_DIR}" ]]; then
  MOUNTS+=(-v "${K3X_ARTIFACTS_DIR}:/artifacts:ro,Z")
  EXTRA_ENV+=(-e "K3X_ARTIFACTS_DIR=/artifacts")
fi

exec "${PODMAN_BIN}" run --rm \
  --userns=keep-id \
  "${NET_FLAG}" \
  "${INTERACTIVE_FLAGS[@]}" \
  "${MOUNTS[@]}" \
  "${EXTRA_ENV[@]}" \
  -w /workspace \
  "${IMAGE_NAME}" \
  "$@"
