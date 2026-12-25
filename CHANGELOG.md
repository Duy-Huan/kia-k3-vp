# Changelog

## [v1.0.0] - 2026-12-25

### feat
- feat(soc): implement K3x virtual platform with VCML, QEMU, ZephyrOS, gem5, and 100% coverage verification (1d74e76)


All notable changes to **K3x Series AI CPU Virtual Platform (`k3x-vp`)** are documented in this file.
Format follows [Conventional Commits](https://www.conventionalcommits.org/) and [Semantic Versioning](https://semver.org/).

## [Unreleased]

### feat
- Initial K3x Virtual Platform architecture (`SystemC` + `VCML` + `QEMU Option A/B` + `gem5 TLM-2.0 classic/ruby` + `ZephyrOS SW/HW Co-Design`).
- Single Rocky Linux 9 Rootless Podman environment (`k3x-vp-env`) with `podman-mnt` support.
- 4-tier verification suite in `verify/` (`unit` per IP -> `subsystem` -> `system` -> `integration`) with mandatory regression & 100% coverage gate.
- Automated hierarchical `.md` and `.html` documentation (`doc/`) and build reports (`build/reports/`).
