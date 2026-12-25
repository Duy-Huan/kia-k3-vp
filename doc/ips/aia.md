# RISC-V AIA (APLIC & IMSIC)

- **IP Key:** `aia`
- **Subsystem:** `sysctl_sub`
- **Base Address:** `0x0C000000 (APLIC-M), 0x0D000000 (APLIC-S), 0x24000000 (IMSIC-M), 0x28000000 (IMSIC-S)`
- **Authoritative Standard Reference:** RISC-V Advanced Interrupt Architecture (AIA) Specification v1.0, Chapters 3 (IMSIC) & 4 (APLIC)
- **Unit Test Directory (TDD):** `verify/unit/aia/`

## Register Map

| Register | Offset | Width | Access | Reset Value | Description |
|---|---|---|---|---|---|
| `DOMAINCFG` | `0x0000` | 32-bit | `RW` | `0x80000000` | APLIC Domain configuration (bit31=RO 1, bit8=IE, bit2=DM, bit0=BE) |
| `SOURCECFG_1` | `0x0004` | 32-bit | `RW` | `0x00000000` | Source configuration array [1..63] (SM[2:0]: 0=inactive, 1=detached, 4=edge1, 5=edge0, 6=level1, 7=level0) |
| `SETIP_0` | `0x1C00` | 32-bit | `RW` | `0x00000000` | Set interrupt-pending bits [31:0] |
| `SETIP_1` | `0x1C04` | 32-bit | `RW` | `0x00000000` | Set interrupt-pending bits [63:32] |
| `SETIPNUM` | `0x1CDC` | 32-bit | `WO` | `0x00000000` | Set interrupt-pending bit by interrupt identity number |
| `IN_CLRIP_0` | `0x1D00` | 32-bit | `RW` | `0x00000000` | Read rectified input / Write-1-to-clear pending bits [31:0] |
| `IN_CLRIP_1` | `0x1D04` | 32-bit | `RW` | `0x00000000` | Read rectified input / Write-1-to-clear pending bits [63:32] |
| `CLRIPNUM` | `0x1DDC` | 32-bit | `WO` | `0x00000000` | Clear interrupt-pending bit by interrupt identity number |
| `SETIE_0` | `0x1E00` | 32-bit | `RW` | `0x00000000` | Set interrupt-enable bits [31:0] |
| `SETIE_1` | `0x1E04` | 32-bit | `RW` | `0x00000000` | Set interrupt-enable bits [63:32] |
| `SETIENUM` | `0x1EDC` | 32-bit | `WO` | `0x00000000` | Set interrupt-enable bit by interrupt identity number |
| `CLRIE_0` | `0x1F00` | 32-bit | `WO` | `0x00000000` | Clear interrupt-enable bits [31:0] |
| `CLRIE_1` | `0x1F04` | 32-bit | `WO` | `0x00000000` | Clear interrupt-enable bits [63:32] |
| `CLRIENUM` | `0x1FDC` | 32-bit | `WO` | `0x00000000` | Clear interrupt-enable bit by interrupt identity number |
| `GENMSI` | `0x3000` | 32-bit | `RW` | `0x00000000` | Generate extemporaneous MSI to IMSIC (HartIndex[31:18], EIID[10:0]) |
| `TARGET_1` | `0x3004` | 32-bit | `RW` | `0x00000001` | Target routing array [1..63] (HartIndex[31:18], IPRIO/EIID) |
| `IDC_IDELIVERY` | `0x4000` | 32-bit | `RW` | `0x00000000` | IDC Hart 0..5 (stride 0x20): Interrupt Delivery Control |
| `IDC_ITHRESHOLD` | `0x4008` | 32-bit | `RW` | `0x00000000` | IDC Hart 0..5: Priority threshold (0 = allow all) |
| `IDC_TOPI` | `0x4018` | 32-bit | `RO` | `0x00000000` | IDC Hart 0..5: Top pending & enabled interrupt (ID[25:16], PRIO[7:0]) |
| `IDC_CLAIMI` | `0x401C` | 32-bit | `RO` | `0x00000000` | IDC Hart 0..5: Claim top interrupt (atomic read-and-clear pending) |
| `IMSIC_SETEIPNUM_LE` | `0x0000` | 32-bit | `WO` | `0x00000000` | IMSIC per-hart (stride 0x1000): Write little-endian EIID to pend MSI |
| `IMSIC_EIP0` | `0x0040` | 32-bit | `RW` | `0x00000000` | IMSIC per-hart: Pending MSI bitmap [31:0] (W1C on claim/clear) |
| `IMSIC_EIE0` | `0x0080` | 32-bit | `RW` | `0xFFFFFFFF` | IMSIC per-hart: Enable MSI bitmap [31:0] |
| `IMSIC_TOPEI` | `0x00C0` | 32-bit | `RO` | `0x00000000` | IMSIC per-hart: Top pending enabled MSI (EIID[26:16]|EIID[10:0]); write clears |
