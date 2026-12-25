# Verification Plan & 100% Coverage Policy

All tests reside under `verify/` and follow a strict bottom-up 4-tier pyramid + mandatory regression and 100% coverage enforcement:

1. **Tier 1 — Unit Tests (`verify/unit/<ip>/`):** Written BEFORE every IP (TDD). Verifies reset values, RW/RO/W1C semantics, edge cases, clock/reset, DMA, and IRQ lines under ASan + UBSan.
2. **Tier 2 — Subsystem Tests (`verify/subsystem/<subsys>/`):** Verifies each subsystem (`rcpu_sub`, `sysctl_sub`, `hsio_sub`, `connectivity_sub`, `lsio_sub`, `multimedia_sub`) in isolation.
3. **Tier 3 — System Tests (`verify/system/`):** Verifies full `k3x_soc` interconnect routing, DMA+AIA flow, IOMMU translation, AP↔RT24 Mailbox/Spinlock IPC, and Ciphers+DPU flows.
4. **Tier 4 — Integration Tests (`verify/integration/`):**
   - Cross-backend bare-metal smoke parity (`QEMU Option A` vs `QEMU Option B` vs `gem5 TLM`)
   - ZephyrOS SW/HW Co-Design (`k3x_ap` + `k3x_rt24`) on QEMU
   - Pre-RTL Architecture Evaluation on gem5 (`--option classic` & `--option ruby`) with `stats.txt` regression bounds
5. **Regression & 100% Coverage Gate (`verify/scripts/run_coverage.sh` & `run_regression.sh`):**
   - Requires **100.0% Line Coverage & 100.0% Function Coverage** across `platform/` and `hosts/stub_host/`.
   - Automatically generates hierarchical `.md` and `.html` reports in `build/reports/` (`cpu/`, `system/`, `subsystems/`, `ips/`).
