# AGENTS.md — Mandatory Rules for K3x Virtual Platform (`k3x-vp`)

Every AI Agent and engineer working on this repository **MUST strictly obey** all rules below. Violation of any rule blocks CI/CD gates and merge requests.

---

## Rule 0: Zero Host Pollution & Container Runtime (`podman-mnt`)

1. **STRICTLY FORBIDDEN** to install any package, compiler, library, Python package, or run build/test/format/simulation tools (`dnf`, `pip`, `cmake`, `make`, `ninja`, `gcc`, `g++`, `ctest`, `qemu`, `gem5`, `west`, `clang-format`, `cppcheck`, `gcovr`) directly on the Host OS.
2. On the Host OS, **ONLY** `git` and rootless Podman are allowed.
3. **MACHINE-SPECIFIC STORAGE RULE (`podman-mnt`):** On this workstation, **ALWAYS use `podman-mnt` instead of `podman`** for building, running, saving, and loading containers so container image layers are stored on the high-capacity `/mnt/nvme1n1p1` volume and **DO NOT fill up the root/home disk**.
   - All scripts (`scripts/build_container.sh`, `scripts/podman_exec.sh`, `scripts/ci_gate.sh`, `scripts/release.sh`) auto-detect `podman-mnt` first (`PODMAN_BIN="${PODMAN_BIN:-$(command -v podman-mnt || command -v podman)}"`). Never override `PODMAN_BIN=podman` on this machine.
4. **SINGLE CONTAINER ENVIRONMENT:** Use **1 single container image** (`k3x-vp-env:latest`, built from `containers/Containerfile` on Rocky Linux 9) for all build, verification, coverage, doc generation, ZephyrOS, QEMU, and gem5 workloads.
5. Every command inside the container MUST run through `./scripts/podman_exec.sh <cmd>` with `--rm --userns=keep-id` and SELinux labels `:Z` (read-write workspace) / `:ro,Z` (read-only artifacts). Inside `containers/Containerfile`, install system packages 100% via `dnf` (`crb` + `epel-release`); **NEVER** use `curl | sh` or `wget | bash`.

---

## Rule 1: Mandatory Test-Driven Development (TDD)

1. **ALWAYS write tests BEFORE developing or modifying any IP, subsystem, or host backend** (Red → Green → Refactor).
2. Before implementing `platform/peripherals/<ip>/`:
   - Define the register schema and standard reference in `specs/registers/<ip>.yaml`.
   - Create failing unit tests in `verify/unit/<ip>/` covering reset values, RW/RO/W1C fields, boundary/unaligned accesses, clock/reset behavior, DMA initiator transactions (if applicable), and IRQ raise/lower behavior.
   - Implement the IP until all unit tests pass under ASan + UBSan and reach 100% coverage.

---

## Rule 2: Mandatory 4-Tier Verification Hierarchy (`verify/`)

All tests MUST live under `verify/` and be executed strictly in bottom-up order:

1. **Tier 1 — Unit Test (`verify/unit/<ip>/`):** Dedicated unit test directory per IP (tested in isolation with `STUB` host + ASan/UBSan).
2. **Tier 2 — Subsystem Test (`verify/subsystem/<subsys>/`):** Independent verification of each subsystem (`rcpu_sub`, `sysctl_sub`, `hsio_sub`, `connectivity_sub`, `lsio_sub`, `multimedia_sub`).
3. **Tier 3 — System Test (`verify/system/`):** Full `k3x_soc` integration on `STUB` host (cross-bus routing, DMA+AIA, IOMMU translation, AP↔RT24 Mailbox/Spinlock, Ciphers+DPU).
4. **Tier 4 — Integration Test (`verify/integration/`):** Full-system SW/HW co-design and architecture evaluation using real CPU hosts (**QEMU Option A**, **QEMU Option B**, and **gem5 TLM-2.0**) running bare-metal smoke and **ZephyrOS**.

---

## Rule 3: ZephyrOS SW/HW Co-Design & Dual-Host Pre-RTL Evaluation

This virtual platform exists for **Pre-RTL SW/HW Co-Design** and **early architecture evaluation before RTL exists**:

1. **ZephyrOS** (`west` + `riscv64-zephyr-elf` Zephyr SDK) MUST be installed inside the single container (`k3x-vp-env`) to compile and run firmware/OS co-design workloads targeting custom K3x boards (`k3x_ap` 6-core SMP and `k3x_rt24`).
2. **QEMU Host (`option-a-ocx` & `option-b-rp`):** Evaluates **HW/SW functional compatibility** (register behavior, interrupts, drivers, AP↔RT24 IPC, storage/network/display models, ZephyrOS & Linux boot).
3. **gem5 Host (`gem5-tlm` via `Gem5ToTlmBridge64` / `TlmToGem5Bridge64`):** Evaluates **microarchitectural feasibility** via `stats.txt`, measuring:
   - Bus throughput & bandwidth utilization
   - Resource contention & queueing latency
   - Coherent caches, cache mismatch, snoop/directory traffic & false-sharing
   - Core IPC and CPC (CPI) across Cluster A/B (X100) and Cluster C/D (A100)
   - Must support both `--option classic` (`CoherentXBar` MOESI) and `--option ruby` (`MESI_Three_Level`) via `./scripts/run_gem5.sh --option <classic|ruby|both>`.

---

## Rule 4: Mandatory Regression Testing & 100% Coverage CI/CD Gate

1. **No CI/CD gate may pass without:**
   - **100% PASS on the full Regression Suite** (`verify/scripts/run_regression.sh` executing `unit` → `subsystem` → `system` → `regression` → `integration`). Skipping or weakening existing tests is strictly forbidden.
   - **100.0% Line Coverage AND 100.0% Function Coverage** enforced by `verify/scripts/run_coverage.sh` (`gcovr --fail-under-line 100 --fail-under-function 100` filtered to `platform/` and `hosts/stub_host/`).
2. Every bug fix MUST add a permanent regression test case to `verify/regression/`.
3. Automated reports in **both `.md` and `.html`** formats MUST be generated under `build/reports/` hierarchically (`cpu/`, `system/`, `subsystems/`, `ips/`) on every coverage/regression/CI run.

---

## Rule 5: Inherit Open-Source VCML & Zero Fabrication of Hardware Specs

1. Maximize reuse of open-source **`machineware-gmbh/vcml`** (`vcml::generic::bus`, `memory`, `clock`, `reset`, `serial::uart`, `sd::sdhci`, `sd::sdcard`, `pci::root`, `eth::ethoc`, `can::bus`, `i2c::bus`, `spi::bus`, `gpio::mmgpio`, `timers::rtc1742`, `ui::display`, `riscv::plic`, `riscv::clint`).
2. For IPs not provided by VCML, **NEVER invent arbitrary register layouts**. Base every custom IP on published industry standards and cite the exact specification in `specs/registers/<ip>.yaml` and `doc/ips/<ip>.md`:
   - RISC-V AIA Spec v1.0 (APLIC & IMSIC), RISC-V IOMMU Spec v1.0
   - ARM MHUv2 (Mailbox), ARM PL330 / AXI-DMA, ARM SP805 (WDOG), ARM PL111 (DPU)
   - OpenTitan (`pwrmgr`, `clkmgr`, `rstmgr`, `aes`, `hmac`, `csrng`, `otp_ctrl`, `pwm`)
   - Chipyard / SiFive (`qspi`), JEDEC JESD223D (UFSHCI 2.2), Synopsys (`dw_i2s`, `DWC_eqos` + IEEE 1588 PTP), UCIe 1.1, Linux `hwspinlock` / `phy-generic`.
3. **Never hardcode addresses or IRQ IDs in C++.** All addresses and IRQs MUST be generated from `specs/memory_map.yaml` and `specs/irq_routing.yaml` via `scripts/gen_specs.py`.
4. **Never use `#ifdef` backend branches inside `platform/soc/k3x_soc.cpp`.** Select CPU host backend (`STUB` | `OCX` | `REMOTE_PORT` | `GEM5`) strictly at link-time via CMake `K3X_CPU_BACKEND`.

---

## Rule 6: Repository Hygiene, `build/`, `doc/`, `upgrade/`, and `golden_spec/`

1. **`golden_spec/` is READ-ONLY.** Never edit `golden_spec/k3x_systemc_vcml_qemu_architecture.html`.
2. **All build outputs MUST live inside `build/`** (CMake presets, `build/generated/`, `build/artifacts/`, `build/m5out/`, `build/reports/`) and `build/` MUST remain in `.gitignore`. No binary (`.img`, `.bin`, `.elf`, `.o`, `.so`, `.a`, `.tar*`) or file > 2 MB may ever be committed to Git.
3. **`doc/` MUST stay synchronized** in both `.md` and `.html` formats via `./scripts/podman_exec.sh python3 scripts/gen_docs.py`.
4. **`upgrade/`** stores versioned implementation plans (`upgrade/<X.Y.Z>.md`, starting with `upgrade/1.0.0.md`). Every version upgrade MUST record its plan in `upgrade/`.

---

## Rule 7: Two-Branch Git Workflow (`dev` → `main`) & Release Handoff

1. **`main` (Production / Release Branch):**
   - **FORBIDDEN** to commit directly or force-push to `main`.
   - Only accepts merges from `dev` (or `hotfix/*`) performed by the **`main`-branch release agent** after all 6 CI/CD gates pass 100%.
   - All annotated release tags (`vX.Y.Z`) live on `main` via `scripts/release.sh`.
2. **`dev` (Integration Branch):**
   - Work in isolated `git worktree` branches (`feat/<ip>`, `fix/<bug>`, `ci/<pipe>`, `docs/<topic>`).
   - Follow **Conventional Commits**: `<type>(<scope>): <subject>` (e.g., `feat(aia): implement RISC-V APLIC and IMSIC per AIA v1.0`).
   - Run `git config core.hooksPath .githooks` to activate local enforcement hooks.
   - Before pushing to `dev`, pass all 6 gates in `./scripts/ci_gate.sh --all`.
   - Push verified work + full testing suite to `origin/dev` and generate/update `HANDOFF_TO_MAIN.md` for the `main`-branch agent to execute the release procedure.
