# System Control & Security Subsystem

Encapsulated in `platform/subsystems/sysctl_sub/`:

- **RISC-V AIA (`k3x_aplic` + `k3x_imsic`)** per RISC-V AIA Spec v1.0 + AP CLINT (`vcml::riscv::clint`).
- **IPC & DMA:** `k3x_mailbox` (AP↔RT24 doorbell), `k3x_spinlock` (32 HW locks), `k3x_dma` (4-ch TLM Initiator).
- **Management:** `k3x_pmu` (PMU, PLL/24M XTAL, Reset, ARM SP805 WDOG, T-Sensor) + `vcml::timers::rtc1742`.
- **Security:** `k3x_ciphers` (TRNG, AES-128-CBC, SM4-CBC, SHA-256, SM3 via OpenSSL 3.x + OTP Efuse).
