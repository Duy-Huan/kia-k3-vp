# SW/HW Co-Design (ZephyrOS) & Pre-RTL Architecture Evaluation (gem5)

## Dual-Host Workflow

1. **QEMU Host (Option A & Option B) — HW/SW Functional Compatibility:**
   - Runs custom ZephyrOS boards (`k3x_ap` 6-core SMP & `k3x_rt24`) and bare-metal smoke (`k3x_smoke.elf`).
   - Validates UART0/R_UART console, AIA APLIC/IMSIC interrupts, AP ↔ RT24 Mailbox doorbell, Hardware Spinlock mutual exclusion, System DMA copies, OpenSSL-backed Ciphers (AES/SHA/SM3/SM4), and storage/display drivers.
2. **gem5 Host (`./scripts/run_gem5.sh --option <classic|ruby|both>`) — Early Microarchitectural Exploration:**
   - Couples gem5 (`DerivO3CPU` for 2× X100 Big Cores + `MinorCPU` for 4× A100 Efficiency Cores) to the **exact same VCML peripherals** via `Gem5ToTlmBridge64` / `TlmToGem5Bridge64`.
   - `--option classic`: Classic `CoherentXBar` + MOESI snooping L1/L2 caches.
   - `--option ruby`: Ruby `MESI_Three_Level` directory-based coherence protocol.
   - Parses `build/m5out/<option>/stats.txt` via `scripts/analyze_gem5_stats.py` and emits `.md` + `.html` reports in `build/reports/cpu/`:
     - **IPC & CPC (CPI)** per X100 / A100 core
     - **Bus Throughput (MB/s & req/s)** on coherent interconnect & TLM MMIO bridge
     - **Resource Contention** (`avgBlockedCycles`, `transDist`, memory queueing latency)
     - **Coherent Caches & Cache Mismatch** (L1I/L1D/L2 miss rates, snoops, invalidations, upgrade requests, writeback dirty counts)
