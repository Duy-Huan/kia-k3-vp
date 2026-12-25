# K3x UFS 2.2 (UFSHCI) & QSPI Flash Controllers

- **IP Key:** `ufs_qspi`
- **Subsystem:** `connectivity_sub`
- **Base Address:** `0x14010000 (UFS), 0x14018000 (QSPI)`
- **Authoritative Standard Reference:** JEDEC JESD223D UFSHCI v2.1/2.2 + Chipyard/SiFive QSPI Flash Controller Specification
- **Unit Test Directory (TDD):** `verify/unit/ufs_qspi/`

## Register Map

| Register | Offset | Width | Access | Reset Value | Description |
|---|---|---|---|---|---|
| `UFS_CAP` | `0x0000` | 32-bit | `RO` | `0x0187011F` | UFSHCI Host Controller Capabilities (32 UTR slots, 64-bit addressing) |
| `UFS_VER` | `0x0008` | 32-bit | `RO` | `0x00000210` | UFSHCI Version 2.1/2.2 |
| `UFS_IS` | `0x0020` | 32-bit | `W1C` | `0x00000000` | Interrupt Status (Bit0: UTRCS, Bit10: UCCS) |
| `UFS_IE` | `0x0024` | 32-bit | `RW` | `0x00000000` | Interrupt Enable |
| `UFS_HCS` | `0x0030` | 32-bit | `RO` | `0x0000000F` | Host Controller Status (DP=1, UTRLRDY=1, UTMRLRDY=1, UCRDY=1) |
| `UFS_HCE` | `0x0034` | 32-bit | `RW` | `0x00000000` | Bit0: Host Controller Enable |
| `UFS_UTRLBA` | `0x0050` | 32-bit | `RW` | `0x00000000` | UTP Transfer Request List Base Address [31:0] |
| `UFS_UTRLDBR` | `0x0058` | 32-bit | `RW` | `0x00000000` | UTP Transfer Request List Doorbell Register |
| `UFS_UICCMD` | `0x0090` | 32-bit | `RW` | `0x00000000` | UIC Command (DME_LINKSTARTUP = 0x16) |
| `QSPI_SCKDIV` | `0x0000` | 32-bit | `RW` | `0x00000003` | SiFive QSPI Serial Clock Divisor |
| `QSPI_CSMODE` | `0x0018` | 32-bit | `RW` | `0x00000000` | Chip Select Mode (AUTO/HOLD/OFF) |
| `QSPI_TXDATA` | `0x0048` | 32-bit | `RW` | `0x00000000` | Transmit Data FIFO (Read returns Bit31=FULL) |
| `QSPI_RXDATA` | `0x004C` | 32-bit | `RO` | `0x80000000` | Receive Data FIFO (Bit31=EMPTY, Bits[7:0]=DATA) |
| `QSPI_FCTRL` | `0x0060` | 32-bit | `RW` | `0x00000001` | Bit0: Flash XIP Memory-Map Enable |
