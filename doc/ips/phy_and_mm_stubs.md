# K3x PHY Stubs (DDR/SerDes/USB3/MIPI/eDP) & Multimedia Stubs (VPU/CSI/GPU)

- **IP Key:** `phy_and_mm_stubs`
- **Subsystem:** `hsio_sub`
- **Base Address:** `0x1A100000 (PHY_STUBS), 0x16010000 (VPU_CSI), 0x16020000 (GPU)`
- **Authoritative Standard Reference:** Linux phy-generic Register Stub + V4L2/DRM Job-Submit Stub Convention
- **Unit Test Directory (TDD):** `verify/unit/phy_and_mm_stubs/`

## Register Map

| Register | Offset | Width | Access | Reset Value | Description |
|---|---|---|---|---|---|
| `DDR_PHY_CTRL` | `0x0000` | 32-bit | `RW` | `0x00000000` | LPDDR4x/5 PHY Init/Training Request |
| `DDR_PHY_STAT` | `0x0004` | 32-bit | `RO` | `0x00000007` | Bit0: INIT_DONE=1; Bit1: CALIB_PASS=1; Bit2: PLL_LOCK=1 |
| `SERDES_MUX_CFG` | `0x0010` | 32-bit | `RW` | `0x000000FF` | 8-Lane SerDes PCIe/USB3 Muxing Config |
| `SERDES_PHY_STAT` | `0x0014` | 32-bit | `RO` | `0x000001FF` | Bit8: PLL_LOCK=1; Bits[7:0]: LANE_UP_MASK=0xFF |
| `USB3_PHY_STAT` | `0x0020` | 32-bit | `RO` | `0x00000003` | Bit0: PHY_READY=1; Bit1: VBUS_VALID=1 |
| `DISP_PHY_STAT` | `0x0030` | 32-bit | `RO` | `0x00000007` | Bit0: MIPI_DSI_LOCK; Bit1: EDP0_HPD; Bit2: EDP1_HPD |
| `VPU_CMD` | `0x0000` | 32-bit | `WO` | `0x00000000` | VPU Decode/Encode Job Submit (Bit0: DEC, Bit1: ENC) |
| `VPU_IRQ_STAT` | `0x0004` | 32-bit | `W1C` | `0x00000000` | Bit0: VPU Done; Bit1: CSI Frame Ready (W1C) |
| `CSI_INJECT` | `0x0008` | 32-bit | `WO` | `0x00000000` | Write non-zero to inject a synthetic MIPI-CSI frame + IRQ |
| `GPU_ID` | `0x0000` | 32-bit | `RO` | `0x4B334750` | GPU Hardware ID ('K3GP') |
| `GPU_JOB_SUBMIT` | `0x0004` | 32-bit | `WO` | `0x00000000` | Write job ID to trigger completion IRQ & increment GPU_JOB_CNT |
| `GPU_IRQ_STAT` | `0x0008` | 32-bit | `W1C` | `0x00000000` | Bit0: GPU Job Done IRQ (W1C) |
| `GPU_JOB_CNT` | `0x000C` | 32-bit | `RO` | `0x00000000` | Completed GPU jobs count |
