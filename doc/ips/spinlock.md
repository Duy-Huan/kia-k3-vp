# K3x 32-Channel Hardware Spinlock

- **IP Key:** `spinlock`
- **Subsystem:** `sysctl_sub`
- **Base Address:** `0x10020000`
- **Authoritative Standard Reference:** Linux Kernel hwspinlock / TI OMAP Hardware Spinlock Specification
- **Unit Test Directory (TDD):** `verify/unit/spinlock/`

## Register Map

| Register | Offset | Width | Access | Reset Value | Description |
|---|---|---|---|---|---|
| `SYSCONFIG` | `0x0000` | 32-bit | `RW` | `0x00000000` | Bit1: SOFTRESET (self-clearing, releases all 32 locks) |
| `SYSSTATUS` | `0x0004` | 32-bit | `RO` | `0x00000001` | Bit0: RESETDONE (1 = ready); Bits[31:16] = lock count (32) |
| `LOCK_STATE` | `0x0008` | 32-bit | `RO` | `0x00000000` | 32-bit bitmap of currently taken hardware spinlocks |
| `LOCK_0_31` | `0x0800` | 32-bit | `RW` | `0x00000000` | 32 lock registers (0x800..0x87C): Read returns 0 & sets taken=1 if free, else returns 1; Write 0 releases lock |
