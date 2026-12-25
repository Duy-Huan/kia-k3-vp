# K3x Series AI CPU Virtual Platform — Documentation Portal

Welcome to the hierarchical design documentation for **`k3x-vp`** (Pre-RTL SW/HW Co-Design & Early Architecture Evaluation Virtual Platform).

Every document in `doc/` is generated in **both Markdown (`.md`) and interactive HTML (`.html`)** from Single Source of Truth YAML specifications under `specs/`.

## Quick Links

- **Golden Reference:** `golden_spec/k3x_systemc_vcml_qemu_architecture.html` (READ-ONLY)
- **System Architecture:** [System Architecture](architecture/system_architecture.md)
- **Memory Map & IRQ Routing:** [Memory Map & IO](architecture/memory_map_io.md)
- **SW/HW Co-Design & gem5 Evaluation:** [Co-Design & Pre-RTL Evaluation](architecture/codesign_and_arch_eval.md)
- **Verification Strategy:** [Verification & 100% Coverage Plan](verification/verification_plan.md)

## Subsystems (7 Domains)

| Subsystem | Description | Document |
|---|---|---|
| Computing Unit | 2× Cluster A/B (X100 Big Core) + 2× Cluster C/D (4× A100 + 3 MB TCM) | [computing_unit](subsystems/computing_unit.md) |
| RCPU Subsystem | Always-On RT24 Real-Time Domain (ZephyrOS, Virtual PMIC/IMU, R_GMAC, 5×R_CAN-FD) | [rcpu_subsystem](subsystems/rcpu_subsystem.md) |
| System Control | RISC-V AIA (APLIC+IMSIC), Mailbox, Spinlock, DMA, PMU/WDOG/RTC, Ciphers | [system_control](subsystems/system_control.md) |
| High Speed I/O | RISC-V IOMMU, PCIe 3.0 Root Complex, USB 3.0, UCIe 64GB/s, SerDes/PHY Stubs | [hsio_subsystem](subsystems/hsio_subsystem.md) |
| Connectivity | eMMC 5.1, UFS 2.2 (UFSHCI), QSPI Flash, 3× GMAC TSN (PTP), USB 2.0 | [connectivity_subsystem](subsystems/connectivity_subsystem.md) |
| Low Speed I/O | APB Bridge: 11×UART, 4×SPI, 7×I2C, 2×SDIO, 5×CAN-FD, 132×GPIO, I2S/PWM/IR/eSPI | [lsio_subsystem](subsystems/lsio_subsystem.md) |
| Multimedia & Display | DPU0/DPU1 (`vcml::ui::display`), VPU 4K + 4×MIPI-CSI, GPU Job Stub | [multimedia_subsystem](subsystems/multimedia_subsystem.md) |

## Custom & Standardized IPs (13 Blocks)

- [RISC-V AIA (APLIC & IMSIC)](ips/aia.md) — *RISC-V Advanced Interrupt Architecture (AIA) Specification v1.0, Chapters 3 (IMSIC) & 4 (APLIC)*
- [K3x Security, Efuse & Crypto Ciphers Engine](ips/ciphers.md) — *OpenTitan aes/hmac/csrng/otp_ctrl Programming Model backed by OpenSSL 3.x EVP (AES-128-CBC/CTR, SHA-256, SM3, TRNG)*
- [K3x System DMA Engine (4-Channel TLM Initiator)](ips/dma.md) — *ARM CoreLink DMA-330 (PL330) / Synopsys AXI-DMAC Channel Programming Model*
- [K3x Display Processing Unit (DPU0 & DPU1)](ips/dpu.md) — *ARM PrimeCell CLCD (PL111) / Linux DRM Simple-Framebuffer Register Convention + vcml::ui::display*
- [K3x RISC-V IOMMU (TLM Address Translator)](ips/iommu.md) — *RISC-V IOMMU Architecture Specification v1.0 (Capabilities, DDTP, Command/Fault Queues, Direct Mapping)*
- [K3x LSIO & RCPU Custom Peripherals (PWM, I2S, IR-RX, eSPI, CAN-FD, USB)](ips/lsio_custom.md) — *OpenTitan pwm + Synopsys dw_i2s + Intel eSPI + NEC IR-RX + Bosch M_CAN (CAN-FD) + xHCI/EHCI*
- [K3x Dual-Core IPC Mailbox (AP <-> RT24)](ips/mailbox.md) — *Golden Spec k3x_mailbox + ARM Message Handling Unit v2 (MHUv2) Doorbell Architecture*
- [K3x PHY Stubs (DDR/SerDes/USB3/MIPI/eDP) & Multimedia Stubs (VPU/CSI/GPU)](ips/phy_and_mm_stubs.md) — *Linux phy-generic Register Stub + V4L2/DRM Job-Submit Stub Convention*
- [K3x Management Unit (PMU, Clock/PLL, Reset, SP805 WDOG, T-Sensor)](ips/pmu.md) — *OpenTitan pwrmgr/clkmgr/rstmgr + ARM PrimeCell SP805 Watchdog Specification*
- [K3x 32-Channel Hardware Spinlock](ips/spinlock.md) — *Linux Kernel hwspinlock / TI OMAP Hardware Spinlock Specification*
- [K3x Gigabit Ethernet MAC with TSN IEEE 1588 PTP](ips/tsn_gmac.md) — *Synopsys DWC_ether_qos (GMAC) + IEEE 1588 Precision Time Protocol Hardware Clock (PHC)*
- [K3x Chiplet UCIe 64GB/s Die-to-Die Bridge](ips/ucie.md) — *Universal Chiplet Interconnect Express (UCIe) Specification v1.1 — D2D Adapter & Link Status*
- [K3x UFS 2.2 (UFSHCI) & QSPI Flash Controllers](ips/ufs_qspi.md) — *JEDEC JESD223D UFSHCI v2.1/2.2 + Chipyard/SiFive QSPI Flash Controller Specification*
