# Handoff to `main`-Branch Release Agent (`k3x-vp` v1.0.0)

This document formally hands off the verified **K3x Series AI CPU Virtual Platform (`k3x-vp`)** implementation and 4-tier verification suite from `dev` to the **`main`-branch release agent** for merge and semantic-versioned release (`v1.0.0`).

> **Governance Reminder (`AGENTS.md` Rule 7):** The development agent has **NOT** committed to or modified `main`. All verified work has been pushed exclusively to `origin/dev`.

---

## 1. Summary of Verified Deliverables

- **Golden Architecture Spec (Read-Only):** `golden_spec/k3x_systemc_vcml_qemu_architecture.html`
  - SHA256 verified: `b9d5b9486bf89918e1e8eb750f5da390965b966832ef30adc406b0d815f28aed`
- **Single Container Environment (`k3x-vp-env:latest`, Rocky Linux 9, `podman-mnt`):**
  - `containers/Containerfile` (100% `dnf` + offline SDKs: SystemC 2.3.4, MachineWare VCML v2026.12.15 + MWR, Xilinx `libsystemctlm-soc`, Xilinx QEMU `riscv64-softmmu`, gem5 v24.1.0.1 with `USE_SYSTEMC=y` + `RUBY_PROTOCOL_MESI_Three_Level=y`, ZephyrOS v4.0.0 + Zephyr SDK 0.17.0 `riscv64-zephyr-elf`).
  - Zero Host Pollution enforced: Host only runs `git` and `podman-mnt`.
- **Platform Architecture (`platform/` + `hosts/`):**
  - 6 VCML Subsystems (`sysctl_sub`, `lsio_sub`, `connectivity_sub`, `multimedia_sub`, `hsio_sub`, `rcpu_sub`) + top-level `k3x_soc` (zero `#ifdef` backend logic).
  - 14 Industry-Standard Custom IPs (`specs/registers/*.yaml`) + VCML standard IP reuse (`uart16550`, `oci2c`, `ocspi`, `sdhci`+`card`, `pci::host`, `mmgpio`, `rtc1742`, `plic`, `clint`, `memory`, `bus`, `clock`, `reset`).
  - 4 Link-Time CPU Host Backends (`K3X_CPU_BACKEND`): `STUB`, `OCX` (`option-a-ocx`), `REMOTE_PORT` (`option-b-rp`), `GEM5` (`gem5-tlm`).
- **Documentation & Plans:**
  - `AGENTS.md`, `README.md`, `upgrade/1.0.0.md`, and synchronized `.md` + `.html` documentation under `doc/` (`scripts/gen_docs.py`).
- **4-Tier Verification Tree (`verify/`):**
  - Tier 1 (`verify/unit/`): 15 IP unit suites (ASan + UBSan).
  - Tier 2 (`verify/subsystem/`): 6 subsystem suites (ASan + UBSan).
  - Tier 3 (`verify/system/` + `verify/regression/`): Full-SoC integration & golden reset regression suites.
  - Tier 4 (`verify/integration/`): QEMU Option A/B + ZephyrOS (AP & RT24) + gem5 (`--option classic` & `--option ruby`).

---

## 2. Verification Results (`./scripts/ci_gate.sh --all`)

All **6/6 CI/CD Gates** passed cleanly inside `localhost/k3x-vp-env:latest` via `podman-mnt`:

| Gate | Stage | Result | Key Evidence |
|---|---|---|---|
| Gate 1 | `hygiene` | **PASS** | `golden_spec/` SHA256 intact, zero files > 2 MB, zero binaries/`build/` tracked, YAML/JSON valid, `doc/` synced, `clang-format --Werror` 0 diffs, `cppcheck` 0 errors |
| Gate 2 | `unit` | **PASS** | 15/15 unit test suites PASS under ASan + UBSan |
| Gate 3 | `subsystem-system` | **PASS** | 6/6 subsystem + system + regression suites PASS under ASan + UBSan (23/23 total) |
| Gate 4 | `regression-coverage` | **PASS** | **Line Coverage: `1759/1759 (100.00%)`** \| **Function Coverage: `174/174 (100.00%)`** |
| Gate 5 | `dual-smoke` | **PASS** | Self-generated firmware (`bootrom.bin`, `k3x_smoke.elf`, `k3x_sys_smoke.elf`, `k3x-vp.dtb`, `zephyr_ap.elf`, `zephyr_rt24.elf`, storage images) + `option-a-ocx`, `option-b-rp`, `gem5-tlm` executables built cleanly |
| Gate 6 | `integration` | **PASS** | QEMU Option A bare-metal & ZephyrOS AP (`CO_DESIGN_PASS`), Option B Remote-Port + ZephyrOS AP & RT24 (`CO_DESIGN_PASS`), gem5 `--option classic` & `--option ruby` both PASS bounds & generated `build/reports/` (`.md` + `.html`) |

### gem5 Pre-RTL Architecture Comparison (`k3x_smoke.elf`)

| Metric | `--option classic` (`CoherentXBar` MOESI) | `--option ruby` (`MESI_Three_Level`) |
|---|---:|---:|
| Simulated Instructions (`sim_insts`) | `215,480` | `35,912` |
| Average IPC (`avg_ipc`) | `1.4998` | `0.3189` |
| Average CPC/CPI (`avg_cpc_cpi`) | `0.9006` | `3.1360` |
| Bus Throughput (`bus_throughput_MB_s`) | `2,336.77 MB/s` | `377.15 MB/s` |
| Bus Transactions (`bus_transactions_total`) | `3,216` | `798` |
| DRAM Avg Queue Latency (`dram_avg_queue_latency_ticks`) | `4,635.63` | `9,677.59` |
| DRAM Bus Utilization (`dram_bus_utilization_pct`) | `6.36%` | `0.39%` |
| L1 Avg Miss Rate (`l1_avg_miss_rate`) | `4.25%` | `0.26%` |
| Coherence / Directory Events | `3,144` | `399` |
| MSHR / Demand Misses | `1,608` | `266` |

---

## 3. Release Procedure for `main`-Branch Agent

Execute the following commands on a clean `main` checkout (with `podman-mnt` available):

```bash
# 1. Sync main and merge verified dev branch (no fast-forward)
git checkout main
git pull --ff-only origin main
git merge --no-ff origin/dev -m "merge(dev): release K3x Virtual Platform v1.0.0"
git push origin main

# 2. Ensure single container image is present (if not already built via podman-mnt)
./scripts/build_container.sh --tag v1.0.0

# 3. Execute semantic release gate (re-runs all 6 CI gates, updates VERSION/CHANGELOG,
#    tags v1.0.0, packages release/k3x-vp-v1.0.0/ + SHA256SUMS, and optionally exports container)
./scripts/release.sh v1.0.0 --export-container

# 4. Push release commit and annotated tag to origin
git push origin main --follow-tags
```

### Offline Air-Gapped Container Export / Load Commands (`podman-mnt`)

```bash
# Export container image tarball (uses podman-mnt automatically)
./scripts/build_container.sh --tag v1.0.0 --export

# Load on target air-gapped workstation
zstd -dc release/containers/k3x-vp-env-v1.0.0.tar.zst | podman-mnt load
```
