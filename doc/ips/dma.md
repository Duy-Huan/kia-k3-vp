# K3x System DMA Engine (4-Channel TLM Initiator)

- **IP Key:** `dma`
- **Subsystem:** `sysctl_sub`
- **Base Address:** `0x10030000`
- **Authoritative Standard Reference:** ARM CoreLink DMA-330 (PL330) / Synopsys AXI-DMAC Channel Programming Model
- **Unit Test Directory (TDD):** `verify/unit/dma/`

## Register Map

| Register | Offset | Width | Access | Reset Value | Description |
|---|---|---|---|---|---|
| `GLOBAL_CTRL` | `0x0000` | 32-bit | `RW` | `0x00000001` | Bit0: DMA_EN; Bit1: SOFT_RST (self-clearing) |
| `IRQ_STAT` | `0x0004` | 32-bit | `W1C` | `0x00000000` | Bits[3:0]: Channel 0..3 Done; Bits[7:4]: Channel 0..3 Bus Error |
| `IRQ_MASK` | `0x0008` | 32-bit | `RW` | `0x000000FF` | Interrupt enable mask for Done[3:0] and Error[7:4] |
| `CH0_SRC_LO` | `0x0040` | 32-bit | `RW` | `0x00000000` | Channel N (stride 0x40, N=0..3): Source address [31:0] |
| `CH0_SRC_HI` | `0x0044` | 32-bit | `RW` | `0x00000000` | Channel N: Source address [63:32] |
| `CH0_DST_LO` | `0x0048` | 32-bit | `RW` | `0x00000000` | Channel N: Destination address [31:0] |
| `CH0_DST_HI` | `0x004C` | 32-bit | `RW` | `0x00000000` | Channel N: Destination address [63:32] |
| `CH0_LEN` | `0x0050` | 32-bit | `RW` | `0x00000000` | Channel N: Transfer length in bytes (max 16 MB) |
| `CH0_CTRL` | `0x0054` | 32-bit | `RW` | `0x00000000` | Bit0: START (triggers TLM copy); Bit1: IRQ_EN; Bit2: FILL_MODE |
| `CH0_STAT` | `0x0058` | 32-bit | `RO` | `0x00000000` | Bit0: BUSY; Bit1: DONE; Bit2: ERR |
| `CH0_XFER_CNT` | `0x005C` | 32-bit | `RO` | `0x00000000` | Bytes transferred in last operation |
