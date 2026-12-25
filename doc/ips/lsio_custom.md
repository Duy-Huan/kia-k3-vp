# K3x LSIO & RCPU Custom Peripherals (PWM, I2S, IR-RX, eSPI, CAN-FD, USB)

- **IP Key:** `lsio_custom`
- **Subsystem:** `lsio_sub`
- **Base Address:** `0x12040000..0x120B0FFF (LSIO), 0x14030000 (USB2), 0x1A020000 (USB3)`
- **Authoritative Standard Reference:** OpenTitan pwm + Synopsys dw_i2s + Intel eSPI + NEC IR-RX + Bosch M_CAN (CAN-FD) + xHCI/EHCI
- **Unit Test Directory (TDD):** `verify/unit/lsio_custom/`

## Register Map

| Register | Offset | Width | Access | Reset Value | Description |
|---|---|---|---|---|---|
| `PWM_CFG` | `0x0000` | 32-bit | `RW` | `0x00000000` | OpenTitan PWM Global Config (Bit31: CNTR_EN, Bits[26:0]: CLK_DIV) |
| `PWM_ENABLE` | `0x0004` | 32-bit | `RW` | `0x00000000` | 20-bit Channel Enable Mask |
| `PWM_DUTY_0` | `0x0010` | 32-bit | `RW` | `0x00000000` | Channel 0..19 Duty Cycle [15:0] & Period [31:16] |
| `I2S_IER` | `0x0000` | 32-bit | `RW` | `0x00000000` | Synopsys dw_i2s Enable Register |
| `I2S_TXDATA` | `0x0004` | 32-bit | `WO` | `0x00000000` | PCM Audio TX Sample Register |
| `I2S_STAT` | `0x0008` | 32-bit | `RO` | `0x00000001` | Bit0: TX_READY; Bits[31:16]: Sample Counter |
| `IR_CTRL` | `0x0000` | 32-bit | `RW` | `0x00000000` | Bit0: IR_EN; Bit1: IRQ_EN |
| `IR_RX_CODE` | `0x0004` | 32-bit | `RW` | `0x00000000` | NEC 32-bit IR Frame (writable for frame injection in VP testing) |
| `ESPI_CTRL` | `0x0000` | 32-bit | `RW` | `0x00000001` | Intel eSPI Channel Enable (Peripheral/VW/OOB/Flash) |
| `ESPI_VW_DATA` | `0x0004` | 32-bit | `RW` | `0x00000000` | eSPI Virtual Wire Payload Register |
| `CAN_CTRL` | `0x0000` | 32-bit | `RW` | `0x00000001` | Bosch M_CAN-style Control (Bit0: INIT, Bit4: FDOE, Bit7: TEST_LOOPBACK) |
| `CAN_TX_ID` | `0x0004` | 32-bit | `RW` | `0x00000000` | CAN-FD TX Frame Arbitration ID |
| `CAN_TX_DATA` | `0x0008` | 32-bit | `WO` | `0x00000000` | CAN-FD TX Data Word (triggers loopback RX when TEST_LOOPBACK=1) |
| `CAN_RX_ID` | `0x000C` | 32-bit | `RO` | `0x00000000` | CAN-FD RX Frame Arbitration ID |
| `CAN_RX_DATA` | `0x0010` | 32-bit | `RO` | `0x00000000` | CAN-FD RX Data Word |
| `USB_CAPLENGTH` | `0x0000` | 32-bit | `RO` | `0x01100020` | xHCI/EHCI Capability Length & HCI Version (v1.10) |
| `USB_USBCMD` | `0x0020` | 32-bit | `RW` | `0x00000000` | Bit0: RUN/STOP; Bit1: HCRST (self-clearing) |
| `USB_USBSTS` | `0x0024` | 32-bit | `W1C` | `0x00000001` | Bit0: HCHalted (1 when stopped); Bit3: EINT (W1C) |
