# K3x Security, Efuse & Crypto Ciphers Engine

- **IP Key:** `ciphers`
- **Subsystem:** `sysctl_sub`
- **Base Address:** `0x11000000`
- **Authoritative Standard Reference:** OpenTitan aes/hmac/csrng/otp_ctrl Programming Model backed by OpenSSL 3.x EVP (AES-128-CBC/CTR, SHA-256, SM3, TRNG)
- **Unit Test Directory (TDD):** `verify/unit/ciphers/`

## Register Map

| Register | Offset | Width | Access | Reset Value | Description |
|---|---|---|---|---|---|
| `CTRL` | `0x0000` | 32-bit | `RW` | `0x00000000` | Bit0: START; Bits[3:1]: ALGO (0=AES128-CBC, 1=AES128-CTR, 2=SHA256, 3=SM3); Bit4: DECRYPT; Bit5: IRQ_EN |
| `STAT` | `0x0004` | 32-bit | `RO` | `0x00000001` | Bit0: IDLE; Bit1: DONE; Bit2: ERR |
| `IRQ_STAT` | `0x0008` | 32-bit | `W1C` | `0x00000000` | Bit0: Crypto Operation Done IRQ (W1C) |
| `SRC_LO` | `0x0010` | 32-bit | `RW` | `0x00000000` | DMA Input Buffer Address [31:0] |
| `SRC_HI` | `0x0014` | 32-bit | `RW` | `0x00000000` | DMA Input Buffer Address [63:32] |
| `DST_LO` | `0x0018` | 32-bit | `RW` | `0x00000000` | DMA Output Buffer Address [31:0] |
| `DST_HI` | `0x001C` | 32-bit | `RW` | `0x00000000` | DMA Output Buffer Address [63:32] |
| `DATA_LEN` | `0x0020` | 32-bit | `RW` | `0x00000000` | Input payload length in bytes (16B multiple for CBC ciphers) |
| `KEY_0_3` | `0x0040` | 32-bit | `RW` | `0x00000000` | 128-bit Symmetric Key [0..3] (0x40..0x4C) |
| `IV_0_3` | `0x0050` | 32-bit | `RW` | `0x00000000` | 128-bit Initialization Vector [0..3] (0x50..0x5C) |
| `DIGEST_0_7` | `0x0060` | 32-bit | `RO` | `0x00000000` | 256-bit SHA256/SM3 Digest Output [0..7] (0x60..0x7C) |
| `TRNG_DATA` | `0x0100` | 32-bit | `RO` | `0x00000000` | OpenSSL RAND_bytes 32-bit hardware random word |
| `EFUSE_0_7` | `0x0200` | 32-bit | `RW` | `0x00000000` | 256-bit OTP Efuse array (Write-Once OR-fuse semantics: bits can only transition 0->1) |
