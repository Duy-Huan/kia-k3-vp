# K3x 64-Bit Memory Map & Interrupt Routing

> Auto-generated from `specs/memory_map.yaml` and `specs/irq_routing.yaml`.

## 1. Global Main Fabrix Address Map

| Region | Base | End | Size | Subsystem | Model | Access / Path | Description |
|---|---|---|---|---|---|---|---|
| `BOOT_ROM` | `0x00000000` | `0x0001FFFF` | 128 KiB | `memory` | `vcml::generic::memory` | RO / Yes (DMI) | Boot ROM / Internal ROM (Reset Vector) |
| `INT_SRAM` | `0x00100000` | `0x0017FFFF` | 512 KiB | `memory` | `vcml::generic::memory` | RW / Yes (DMI) | Internal SRAM for SPL / OpenSBI / Zephyr early boot |
| `TCM_CLUSTER_C` | `0x00400000` | `0x0057FFFF` | 1 MiB | `memory` | `vcml::generic::memory` | RW / Yes (DMI) | Cluster C (2x A100) Tightly Coupled Memory (1.5 MB) |
| `TCM_CLUSTER_D` | `0x00580000` | `0x006FFFFF` | 1 MiB | `memory` | `vcml::generic::memory` | RW / Yes (DMI) | Cluster D (2x A100) Tightly Coupled Memory (1.5 MB) |
| `QSPI_XIP` | `0x08000000` | `0x08FFFFFF` | 16 MiB | `connectivity_sub` | `vcml::generic::memory` | RO / Yes (DMI) | QSPI NOR Flash XIP Direct Read Window |
| `AIA_APLIC_M` | `0x0C000000` | `0x0C007FFF` | 32 KiB | `sysctl_sub` | `k3x::k3x_aplic` | RW / MMIO | RISC-V AIA APLIC Machine Domain (RISC-V AIA Spec v1.0 Ch. 4) |
| `AIA_APLIC_S` | `0x0D000000` | `0x0D007FFF` | 32 KiB | `sysctl_sub` | `k3x::k3x_aplic` | RW / MMIO | RISC-V AIA APLIC Supervisor Domain (RISC-V AIA Spec v1.0 Ch. 4) |
| `CLINT_AP` | `0x0E000000` | `0x0E00FFFF` | 64 KiB | `sysctl_sub` | `vcml::riscv::clint` | RW / MMIO | AP Cluster CLINT (mtime / mtimecmp / msip for 6 harts) |
| `PMU` | `0x10000000` | `0x10000FFF` | 4 KiB | `sysctl_sub` | `k3x::k3x_pmu` | RW / MMIO | Main PMU, Clock/Reset/PLL/XTALOSC, WDOG (SP805), T-Sensor |
| `RTC` | `0x10004000` | `0x10004FFF` | 4 KiB | `sysctl_sub` | `vcml::timers::rtc1742` | RW / MMIO | Real-Time Clock (DS1742 VCML Built-in) |
| `MAILBOX` | `0x10010000` | `0x10010FFF` | 4 KiB | `sysctl_sub` | `k3x::k3x_mailbox` | RW / MMIO | Dual-Core AP <-> RT24 IPC Doorbell Mailbox (ARM MHUv2 + Golden Spec) |
| `SPINLOCK` | `0x10020000` | `0x10020FFF` | 4 KiB | `sysctl_sub` | `k3x::k3x_spinlock` | RW / MMIO | 32-Channel Hardware Spinlock (Linux hwspinlock / OMAP convention) |
| `SYSTEM_DMA` | `0x10030000` | `0x10030FFF` | 4 KiB | `sysctl_sub` | `k3x::k3x_dma` | RW / MMIO | System DMA Engine (4-Ch TLM Initiator, ARM PL330/AXI-DMA convention) |
| `CIPHERS` | `0x11000000` | `0x1100FFFF` | 64 KiB | `sysctl_sub` | `k3x::k3x_ciphers` | RW / MMIO | Security, Efuse & Ciphers (TRNG/AES/SHA/ECC/RSA/SM2-4 via OpenSSL 3) |
| `LSIO_BASE` | `0x12000000` | `0x12FFFFFF` | 16 MiB | `lsio_sub` | `vcml::generic::bus` | RW / MMIO | Low Speed I/O APB Bridge (11xUART, 4xSPI, 7xI2C, 2xSDIO, 5xCAN-FD, 132xGPIO, 6xI2S, 20xPWM, 2xIR-RX, eSPI) |
| `EMMC` | `0x14000000` | `0x14000FFF` | 4 KiB | `connectivity_sub` | `vcml::sd::sdhci` | RW / MMIO | eMMC 5.1 / SD 3.0 Host Controller (VCML SDHCI + ADMA2) |
| `UFS` | `0x14010000` | `0x14013FFF` | 16 KiB | `connectivity_sub` | `k3x::k3x_ufs_ctrl` | RW / MMIO | UFS 2.2 Host Controller (JEDEC JESD223D UFSHCI 2.2) |
| `QSPI` | `0x14018000` | `0x14018FFF` | 4 KiB | `connectivity_sub` | `k3x::k3x_qspi` | RW / MMIO | QSPI NOR/NAND Flash Controller (Chipyard/SiFive QSPI) |
| `GMAC0` | `0x14020000` | `0x14020FFF` | 4 KiB | `connectivity_sub` | `k3x::k3x_tsn_gmac` | RW / MMIO | GMAC0 with TSN IEEE 1588 PTP PHC |
| `GMAC1` | `0x14021000` | `0x14021FFF` | 4 KiB | `connectivity_sub` | `k3x::k3x_tsn_gmac` | RW / MMIO | GMAC1 with TSN IEEE 1588 PTP PHC |
| `GMAC2` | `0x14022000` | `0x14022FFF` | 4 KiB | `connectivity_sub` | `k3x::k3x_tsn_gmac` | RW / MMIO | GMAC2 with TSN IEEE 1588 PTP PHC |
| `USB2_HOST` | `0x14030000` | `0x14033FFF` | 16 KiB | `connectivity_sub` | `k3x::k3x_usb_ctrl` | RW / MMIO | USB 2.0 EHCI/OHCI Host Controller |
| `DPU0` | `0x16000000` | `0x16003FFF` | 16 KiB | `multimedia_sub` | `k3x::k3x_dpu` | RW / MMIO | Display Controller DPU0 (ARM PL111/DRM simple-fb + vcml::ui::display) |
| `DPU1` | `0x16004000` | `0x16007FFF` | 16 KiB | `multimedia_sub` | `k3x::k3x_dpu` | RW / MMIO | Display Controller DPU1 (ARM PL111/DRM simple-fb + vcml::ui::display) |
| `VPU_CSI` | `0x16010000` | `0x16013FFF` | 16 KiB | `multimedia_sub` | `k3x::k3x_vpu_csi_stub` | RW / MMIO | VPU (H.264/H.265 4K) + 4x MIPI-CSI Frame Injector Stub |
| `GPU` | `0x16020000` | `0x1602FFFF` | 64 KiB | `multimedia_sub` | `k3x::k3x_gpu_stub` | RW / MMIO | GPU (OpenCL/OpenGLES/Vulkan) Register & Job-Submit IRQ Stub |
| `RCPU_WINDOW` | `0x18000000` | `0x18FFFFFF` | 16 MiB | `rcpu_sub` | `vcml::generic::bus` | RW / MMIO | RCPU Always-On Subsystem Window (RT24 SRAM, PLIC, CLINT, R_UART, R_GMAC, R_CAN, R_SPI/IMU, R_I2C/PMIC, R_GPIO) |
| `IOMMU` | `0x1A000000` | `0x1A00FFFF` | 64 KiB | `hsio_sub` | `k3x::k3x_iommu` | RW / MMIO | RISC-V IOMMU v1.0 (Bypass + Sv39/Sv48 IOVA -> PA TLM Translator) |
| `USB3_HSIO` | `0x1A020000` | `0x1A02FFFF` | 64 KiB | `hsio_sub` | `k3x::k3x_usb_ctrl` | RW / MMIO | USB 3.0 xHCI Subsystem (2x Host, 1x Combo, 1x DRD) |
| `PHY_STUBS` | `0x1A100000` | `0x1A1FFFFF` | 1 MiB | `hsio_sub` | `k3x::k3x_phy_stubs` | RW / MMIO | DDR / SerDes 8-Lane / USB3 / MIPI-DSI / eDP PHY Register Stubs |
| `PCIE_ECAM` | `0x20000000` | `0x23FFFFFF` | 64 MiB | `hsio_sub` | `vcml::pci::root` | RW / MMIO | PCIe 3.0 Root Complex ECAM Configuration Space |
| `AIA_IMSIC_M` | `0x24000000` | `0x2400FFFF` | 64 KiB | `sysctl_sub` | `k3x::k3x_imsic` | RW / MMIO | RISC-V AIA IMSIC Machine Interrupt Files (MSI Target) |
| `AIA_IMSIC_S` | `0x28000000` | `0x2800FFFF` | 64 KiB | `sysctl_sub` | `k3x::k3x_imsic` | RW / MMIO | RISC-V AIA IMSIC Supervisor Interrupt Files (MSI Target) |
| `UCIE_APERTURE` | `0x40000000` | `0x4FFFFFFF` | 256 MiB | `hsio_sub` | `k3x::k3x_ucie_bridge` | RW / MMIO | UCIe 64GB/s Chiplet D2D Bridge Registers & Remote Aperture (UCIe 1.1) |
| `PCIE_MMIO32` | `0x50000000` | `0x7FFFFFFF` | 768 MiB | `hsio_sub` | `vcml::pci::root` | RW / MMIO | PCIe 3.0 Root Complex MMIO32 BAR Window |
| `LPDDR` | `0x80000000` | `0x8FFFFFFF` | 256 MiB | `memory` | `vcml::generic::memory` | RW / Yes (DMI) | External LPDDR4x/LPDDR5 Main Memory (Host DMI / mmap Fast-Path) |

### Sub-Bus Map: `LSIO_BASE` (Base `0x12000000`)

| Subregion | Absolute Addr | Offset | Size | Model | Description |
|---|---|---|---|---|---|
| `UART0` | `0x12000000` | `+0x000000` | 4 KiB | `vcml::serial::uart` | UART0 (AP Console) |
| `UART1_10` | `0x12001000` | `+0x001000` | 40 KiB | `vcml::serial::uart` | UART1..UART10 (10x 4KB) |
| `SPI0_3` | `0x12010000` | `+0x010000` | 16 KiB | `vcml::spi::ocspi` | 4x SPI Master |
| `I2C0_6` | `0x12020000` | `+0x020000` | 28 KiB | `vcml::i2c::ocores` | 7x I2C Master |
| `SDIO0_1` | `0x12030000` | `+0x030000` | 8 KiB | `vcml::sd::sdhci` | 2x SDIO Controller |
| `CAN0_4` | `0x12040000` | `+0x040000` | 20 KiB | `k3x::k3x_canfd` | 5x CAN-FD Controller |
| `GPIO_BANKS` | `0x12050000` | `+0x050000` | 20 KiB | `vcml::gpio::mmgpio` | 5x 32-bit GPIO Banks (132 active pins) |
| `I2S0_5` | `0x12080000` | `+0x080000` | 24 KiB | `k3x::k3x_i2s` | 6x I2S/PCM (Synopsys dw_i2s) |
| `PWM0_19` | `0x12090000` | `+0x090000` | 16 KiB | `k3x::k3x_pwm` | 20x PWM Channels (OpenTitan pwm) |
| `IR_RX0_1` | `0x120A0000` | `+0x0A0000` | 8 KiB | `k3x::k3x_ir_rx` | 2x NEC IR-RX Receiver |
| `ESPI` | `0x120B0000` | `+0x0B0000` | 4 KiB | `k3x::k3x_espi` | eSPI Channel Controller (Intel eSPI) |

### Sub-Bus Map: `RCPU_WINDOW` (Base `0x18000000`)

| Subregion | Absolute Addr | Offset | Size | Model | Description |
|---|---|---|---|---|---|
| `RCPU_SRAM` | `0x18000000` | `+0x000000` | 256 KiB | `vcml::generic::memory` | RT24 Local SRAM (256 KB) |
| `RCPU_PLIC` | `0x18100000` | `+0x100000` | 256 KiB | `vcml::riscv::plic` | RT24 Local PLIC |
| `RCPU_CLINT` | `0x18140000` | `+0x140000` | 64 KiB | `vcml::riscv::clint` | RT24 Local CLINT |
| `RCPU_UART0` | `0x18200000` | `+0x200000` | 4 KiB | `vcml::serial::uart` | R_UART0 (Zephyr RT24 Console) |
| `RCPU_UART1_5` | `0x18201000` | `+0x201000` | 20 KiB | `vcml::serial::uart` | R_UART1..5 |
| `RCPU_GPIO` | `0x18210000` | `+0x210000` | 8 KiB | `vcml::gpio::mmgpio` | 36x R_GPIO |
| `RCPU_I2C` | `0x18220000` | `+0x220000` | 8 KiB | `vcml::i2c::ocores` | 2x R_I2C (Virtual PMIC) |
| `RCPU_SPI` | `0x18230000` | `+0x230000` | 8 KiB | `vcml::spi::ocspi` | 2x R_SPI (Virtual IMU) |
| `RCPU_CAN` | `0x18240000` | `+0x240000` | 20 KiB | `k3x::k3x_canfd` | 5x R_CAN-FD |
| `RCPU_GMAC` | `0x18250000` | `+0x250000` | 4 KiB | `k3x::k3x_tsn_gmac` | R_GMAC |
| `RCPU_MISC` | `0x18260000` | `+0x260000` | 16 KiB | `k3x::k3x_rcpu_misc` | R_PWM(10), R_I2S(2), R_eSPI, Wakeup |

## 2. AP Cluster Wired Interrupts (RISC-V AIA APLIC)

| IRQ ID | Source | Target | Trigger | Description |
|---|---|---|---|---|
| `1` | `lsio.uart0` | `ap_aplic` | level | UART0 AP Console |
| `2` | `lsio.uart1` | `ap_aplic` | level | UART1 |
| `3` | `lsio.uart2` | `ap_aplic` | level | UART2 |
| `4` | `lsio.uart3` | `ap_aplic` | level | UART3 |
| `5` | `lsio.uart4` | `ap_aplic` | level | UART4 |
| `6` | `lsio.uart5` | `ap_aplic` | level | UART5 |
| `7` | `lsio.uart6` | `ap_aplic` | level | UART6 |
| `8` | `lsio.uart7` | `ap_aplic` | level | UART7 |
| `9` | `lsio.uart8` | `ap_aplic` | level | UART8 |
| `10` | `lsio.uart9` | `ap_aplic` | level | UART9 |
| `11` | `lsio.uart10` | `ap_aplic` | level | UART10 |
| `16` | `lsio.spi0` | `ap_aplic` | level | SPI0..3 aggregate/ch0 |
| `17` | `lsio.i2c0` | `ap_aplic` | level | I2C0..6 aggregate/ch0 |
| `18` | `lsio.can0` | `ap_aplic` | level | CAN-FD0..4 aggregate/ch0 |
| `19` | `lsio.gpio0` | `ap_aplic` | level | GPIO Banks 0..4 |
| `20` | `lsio.sdio0` | `ap_aplic` | level | SDIO0 |
| `21` | `lsio.sdio1` | `ap_aplic` | level | SDIO1 |
| `22` | `lsio.i2s` | `ap_aplic` | level | 6x I2S/PCM |
| `23` | `lsio.pwm` | `ap_aplic` | level | 20x PWM |
| `24` | `lsio.ir_rx` | `ap_aplic` | level | 2x IR-RX |
| `25` | `lsio.espi` | `ap_aplic` | level | eSPI Channel |
| `32` | `conn.emmc` | `ap_aplic` | level | eMMC 5.1 / SD 3.0 |
| `33` | `conn.ufs` | `ap_aplic` | level | UFS 2.2 UFSHCI |
| `34` | `conn.qspi` | `ap_aplic` | level | QSPI Flash |
| `35` | `conn.usb2` | `ap_aplic` | level | USB 2.0 Host |
| `36` | `conn.gmac0` | `ap_aplic` | level | GMAC0 TSN |
| `37` | `conn.gmac1` | `ap_aplic` | level | GMAC1 TSN |
| `38` | `conn.gmac2` | `ap_aplic` | level | GMAC2 TSN |
| `40` | `sysctl.mailbox_ap` | `ap_aplic` | level | Mailbox RT24 -> AP Doorbell |
| `41` | `sysctl.dma` | `ap_aplic` | level | System DMA Completion/Error |
| `42` | `sysctl.wdog` | `ap_aplic` | level | Watchdog Timer |
| `43` | `sysctl.rtc` | `ap_aplic` | level | RTC Alarm |
| `44` | `sysctl.pmu` | `ap_aplic` | level | PMU Power/Thermal Event |
| `45` | `sysctl.tsensor` | `ap_aplic` | level | T-Sensor Thermal Trip |
| `46` | `sysctl.ciphers` | `ap_aplic` | level | Ciphers Engine Completion |
| `48` | `mm.dpu0_vsync` | `ap_aplic` | level | DPU0 60Hz VSYNC |
| `49` | `mm.dpu1_vsync` | `ap_aplic` | level | DPU1 60Hz VSYNC |
| `50` | `mm.vpu` | `ap_aplic` | level | VPU DEC/ENC Done |
| `51` | `mm.csi` | `ap_aplic` | level | MIPI-CSI A..D Frame Ready |
| `52` | `mm.gpu` | `ap_aplic` | level | GPU Job Done |

## 3. AP Cluster MSI Interrupts (RISC-V AIA IMSIC)

| MSI ID | Source | Target | Description |
|---|---|---|---|
| `1` | `hsio.pcie` | IMSIC (`0x24000000`) | PCIe 3.0 Root Complex MSI |
| `2` | `hsio.usb3` | IMSIC (`0x24000000`) | USB 3.0 xHCI MSI |
| `3` | `hsio.iommu` | IMSIC (`0x24000000`) | RISC-V IOMMU Fault/CQ MSI |
| `4` | `hsio.ucie` | IMSIC (`0x24000000`) | UCIe Chiplet Remote Doorbell MSI |

## 4. RCPU RT24 Local Interrupts (PLIC)

| IRQ ID | Source | Target | Trigger | Description |
|---|---|---|---|---|
| `1` | `sysctl.mailbox_rt` | `rcpu_plic` | level | Mailbox AP -> RT24 Doorbell |
| `2` | `rcpu.uart0` | `rcpu_plic` | level | R_UART0 Zephyr Console |
| `3` | `rcpu.gmac` | `rcpu_plic` | level | R_GMAC |
| `4` | `rcpu.can0` | `rcpu_plic` | level | 5x R_CAN-FD |
| `5` | `rcpu.spi0` | `rcpu_plic` | level | R_SPI0 (Virtual IMU) |
| `6` | `rcpu.i2c0` | `rcpu_plic` | level | R_I2C0 (Virtual PMIC) |
| `7` | `rcpu.wakeup` | `rcpu_plic` | level | Always-On Wakeup Trigger |
