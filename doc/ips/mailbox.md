# K3x Dual-Core IPC Mailbox (AP <-> RT24)

- **IP Key:** `mailbox`
- **Subsystem:** `sysctl_sub`
- **Base Address:** `0x10010000`
- **Authoritative Standard Reference:** Golden Spec k3x_mailbox + ARM Message Handling Unit v2 (MHUv2) Doorbell Architecture
- **Unit Test Directory (TDD):** `verify/unit/mailbox/`

## Register Map

| Register | Offset | Width | Access | Reset Value | Description |
|---|---|---|---|---|---|
| `MSG_AP2RT` | `0x0000` | 32-bit | `RW` | `0x00000000` | 32-bit payload register from AP Cluster to RT24 |
| `MSG_RT2AP` | `0x0004` | 32-bit | `RW` | `0x00000000` | 32-bit payload register from RT24 to AP Cluster |
| `DOORBELL` | `0x0008` | 32-bit | `WO` | `0x00000000` | Bit0: Ring RT24 IRQ; Bit1: Ring AP IRQ |
| `IRQ_STAT` | `0x000C` | 32-bit | `W1C` | `0x00000000` | Bit0: RT24 IRQ pending; Bit1: AP IRQ pending (Write-1-to-Clear) |
| `IRQ_MASK` | `0x0010` | 32-bit | `RW` | `0x00000003` | Bit0: Enable RT24 IRQ output; Bit1: Enable AP IRQ output |
| `AP2RT_DATA0` | `0x0014` | 32-bit | `RW` | `0x00000000` | Extended shared payload slot 0 (AP -> RT24) |
| `RT2AP_DATA0` | `0x0018` | 32-bit | `RW` | `0x00000000` | Extended shared payload slot 0 (RT24 -> AP) |
| `VERSION_ID` | `0x00FC` | 32-bit | `RO` | `0x4B330100` | Mailbox IP Revision ('K3' v1.0) |
