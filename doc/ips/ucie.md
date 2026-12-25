# K3x Chiplet UCIe 64GB/s Die-to-Die Bridge

- **IP Key:** `ucie`
- **Subsystem:** `hsio_sub`
- **Base Address:** `0x40000000 (Regs 0x40000000..0x40000FFF, Remote Aperture 0x40010000..0x4FFFFFFF)`
- **Authoritative Standard Reference:** Universal Chiplet Interconnect Express (UCIe) Specification v1.1 — D2D Adapter & Link Status
- **Unit Test Directory (TDD):** `verify/unit/ucie/`

## Register Map

| Register | Offset | Width | Access | Reset Value | Description |
|---|---|---|---|---|---|
| `LINK_CTRL` | `0x0000` | 32-bit | `RW` | `0x00000001` | Bit0: LINK_EN; Bit1: LOOPBACK_MODE (single-die verification); Bit2: RETRAIN |
| `LINK_STAT` | `0x0004` | 32-bit | `RO` | `0x00000003` | Bit0: LINK_UP; Bit1: TRAINING_DONE; Bits[15:8]: Speed GT/s (16) |
| `REMOTE_BASE` | `0x0008` | 32-bit | `RW` | `0x00000000` | Remote Die physical address offset applied to aperture transactions |
| `TX_COUNT` | `0x000C` | 32-bit | `RO` | `0x00000000` | Total TLM transactions forwarded across UCIe D2D link |
| `DOORBELL` | `0x0010` | 32-bit | `WO` | `0x00000000` | Write non-zero to trigger peer/MSI doorbell interrupt |
| `IRQ_STAT` | `0x0014` | 32-bit | `W1C` | `0x00000000` | Bit0: Remote Doorbell IRQ pending (W1C) |
