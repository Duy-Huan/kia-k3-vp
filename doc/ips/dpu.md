# K3x Display Processing Unit (DPU0 & DPU1)

- **IP Key:** `dpu`
- **Subsystem:** `multimedia_sub`
- **Base Address:** `0x16000000 (DPU0), 0x16004000 (DPU1)`
- **Authoritative Standard Reference:** ARM PrimeCell CLCD (PL111) / Linux DRM Simple-Framebuffer Register Convention + vcml::ui::display
- **Unit Test Directory (TDD):** `verify/unit/dpu/`

## Register Map

| Register | Offset | Width | Access | Reset Value | Description |
|---|---|---|---|---|---|
| `CTRL` | `0x0000` | 32-bit | `RW` | `0x00000000` | Bit0: DPU_EN; Bit1: VSYNC_IRQ_EN; Bits[3:2]: Format (0=XRGB8888, 1=RGB565) |
| `WIDTH` | `0x0004` | 32-bit | `RW` | `0x00000280` | Active horizontal pixels (default 640, max 3840) |
| `HEIGHT` | `0x0008` | 32-bit | `RW` | `0x000001E0` | Active vertical lines (default 480, max 2160) |
| `STRIDE` | `0x000C` | 32-bit | `RW` | `0x00000A00` | Framebuffer line stride in bytes |
| `FB_ADDR_LO` | `0x0010` | 32-bit | `RW` | `0x00000000` | Framebuffer physical address [31:0] |
| `FB_ADDR_HI` | `0x0014` | 32-bit | `RW` | `0x00000000` | Framebuffer physical address [63:32] |
| `IRQ_STAT` | `0x0018` | 32-bit | `W1C` | `0x00000000` | Bit0: VSYNC Frame Done IRQ; Bit1: DMA Bus Error IRQ |
| `FRAME_CNT` | `0x001C` | 32-bit | `RO` | `0x00000000` | Monotonic rendered frame counter |
| `TRIGGER_SCAN` | `0x0020` | 32-bit | `WO` | `0x00000000` | Write 1 to force immediate DMA framebuffer scanout + VSYNC IRQ (deterministic test) |
