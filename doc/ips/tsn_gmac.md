# K3x Gigabit Ethernet MAC with TSN IEEE 1588 PTP

- **IP Key:** `tsn_gmac`
- **Subsystem:** `connectivity_sub`
- **Base Address:** `0x14020000 (GMAC0), 0x14021000 (GMAC1), 0x14022000 (GMAC2), 0x18250000 (R_GMAC)`
- **Authoritative Standard Reference:** Synopsys DWC_ether_qos (GMAC) + IEEE 1588 Precision Time Protocol Hardware Clock (PHC)
- **Unit Test Directory (TDD):** `verify/unit/tsn_gmac/`

## Register Map

| Register | Offset | Width | Access | Reset Value | Description |
|---|---|---|---|---|---|
| `MAC_CONFIG` | `0x0000` | 32-bit | `RW` | `0x00000000` | Bit0: RE (RX En); Bit1: TE (TX En); Bit12: LM (Loopback); Bit14: FES (1000M) |
| `MAC_VERSION` | `0x0010` | 32-bit | `RO` | `0x00003751` | DWC_eqos compatible core version |
| `IRQ_STAT` | `0x0038` | 32-bit | `W1C` | `0x00000000` | Bit0: TX_DONE; Bit1: RX_READY; Bit2: PTP_ALARM (W1C) |
| `IRQ_EN` | `0x003C` | 32-bit | `RW` | `0x00000000` | Interrupt enable mask |
| `TX_DATA` | `0x0040` | 32-bit | `WO` | `0x00000000` | TX Frame FIFO word (loopback feeds RX FIFO when LM=1) |
| `RX_DATA` | `0x0044` | 32-bit | `RO` | `0x00000000` | RX Frame FIFO word |
| `FIFO_STAT` | `0x0048` | 32-bit | `RO` | `0x00000000` | Bits[15:0]: RX words available; Bits[31:16]: TX words sent |
| `PTP_CTRL` | `0x0B00` | 32-bit | `RW` | `0x00000001` | Bit0: TSENA (IEEE 1588 Timestamp Enable) |
| `PTP_SEC` | `0x0B08` | 32-bit | `RO` | `0x00000000` | PTP Hardware Clock Seconds (synced to sc_time_stamp()) |
| `PTP_NSEC` | `0x0B0C` | 32-bit | `RO` | `0x00000000` | PTP Hardware Clock Nanoseconds (0..999999999) |
| `TSN_TAS_CTRL` | `0x0C00` | 32-bit | `RW` | `0x00000000` | IEEE 802.1Qbv Time-Aware Shaper Gate Control |
