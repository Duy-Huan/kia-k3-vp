# K3x System Architecture (SystemC / VCML + QEMU + gem5)

## Purpose: Pre-RTL SW/HW Co-Design & Early Architecture Exploration

`k3x-vp` decouples the SystemC/VCML SoC (`platform/soc/k3x_soc`) from the CPU host via a single link-time hardware interface (`hosts/include/k3x_cpu_host.h`), enabling **four interchangeable CPU backends** with zero `#ifdef` in `k3x_soc.cpp`:

| Backend (`K3X_CPU_BACKEND`) | Purpose | Fast-Path / Timing |
|---|---|---|
| `STUB` | Unit, Subsystem, System, Regression & 100% Coverage (`<5s` build) | Direct TLM-2.0 + DMI mock |
| `OCX` (Option A) | QEMU In-Process (DMI fast-path) HW/SW Co-Design | TLM-2.0 LT + DMI (`50 us` quantum) |
| `REMOTE_PORT` (Option B) | Out-of-Process `Xilinx/qemu` + `libsystemctlm-soc` (AP + RT24) | Unix Socket + shared `mmap` RAM |
| `GEM5` | Pre-RTL Microarchitecture Evaluation (`--option classic|ruby`) | `Gem5ToTlmBridge64` / `TlmToGem5Bridge64` → `stats.txt` |

## Topology Overview

```text
  [ QEMU AP 6-Core / gem5 Cluster A-D ]      [ QEMU RT24 / RCPU Host ]
                    |                                    |
         hosts/include/k3x_cpu_host.h         k3x_rcpu_sub (Always-On)
                    |                                    |
        +===========v====================================v===========+
        |       Main Fabrix Bus (vcml::generic::bus 64-bit TLM2)     |
        +===+=========+===========+===========+===========+==========+
            |         |           |           |           |
         Memory    SysCtl       HSIO     Connectivity   LSIO / MM
        ROM/SRAM  AIA/MBox     IOMMU     eMMC/UFS/QSPI  11xUART/CAN
        TCM/DDR   DMA/PMU    PCIe/USB3    3xGMAC TSN    GPIO/PWM/I2S
                  Ciphers    UCIe/PHYs       USB2       DPU0-1/VPU/GPU
```

## Interconnect & Synchronization

- **Loosely-Timed (LT) Quantum:** `50 us` default (`specs/memory_map.yaml`).
- **DMI Fast-Path:** Boot ROM (`0x0000_0000`), Internal SRAM (`0x0010_0000`), Cluster C/D TCM (`0x0040_0000`), QSPI XIP (`0x0800_0000`), and LPDDR4x/5 (`0x8000_0000`).
- **Interrupt Architecture:** RISC-V AIA v1.0 (`APLIC` for wired IRQs 1..55, `IMSIC` for HSIO MSI) on AP Cluster; independent local `PLIC` + `CLINT` on RT24.
