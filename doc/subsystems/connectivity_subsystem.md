# Connectivity Subsystem

Encapsulated in `platform/subsystems/connectivity_sub/`:

- **eMMC 5.1 / SD 3.0:** `vcml::sd::sdhci` + `vcml::sd::sdcard` at `0x1400_0000`.
- **UFS 2.2 (`k3x_ufs_ctrl`):** JEDEC JESD223D UFSHCI 2.2 at `0x1401_0000`.
- **QSPI Flash (`k3x_qspi`):** Chipyard/SiFive QSPI at `0x1401_8000` + 16 MB XIP window at `0x0800_0000`.
- **3× GMAC TSN (`k3x_tsn_gmac`):** `0x1402_0000..0x1402_2FFF` with IEEE 1588 PTP PHC.
- **USB 2.0 Host (`k3x_usb_ctrl`):** `0x1403_0000`.
