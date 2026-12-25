# K3x RISC-V IOMMU (TLM Address Translator)

- **IP Key:** `iommu`
- **Subsystem:** `hsio_sub`
- **Base Address:** `0x1A000000`
- **Authoritative Standard Reference:** RISC-V IOMMU Architecture Specification v1.0 (Capabilities, DDTP, Command/Fault Queues, Direct Mapping)
- **Unit Test Directory (TDD):** `verify/unit/iommu/`

## Register Map

| Register | Offset | Width | Access | Reset Value | Description |
|---|---|---|---|---|---|
| `CAPABILITIES_LO` | `0x0000` | 32-bit | `RO` | `0x00000310` | RISC-V IOMMU v1.0 Capabilities [31:0] (Version=1.0, Sv39=1, Sv48=1) |
| `CAPABILITIES_HI` | `0x0004` | 32-bit | `RO` | `0x00000001` | RISC-V IOMMU v1.0 Capabilities [63:32] (MSI_FLAT=1) |
| `FCTL` | `0x0008` | 32-bit | `RW` | `0x00000000` | Feature Control (Bit0: BE, Bit1: WSI, Bit2: GXL) |
| `DDTP_LO` | `0x0010` | 32-bit | `RW` | `0x00000000` | Device Directory Table Pointer [31:0] (Bits[3:0]=IOMMU_MODE: 0=Off, 1=Bare/Bypass, 2=1LVL) |
| `DDTP_HI` | `0x0014` | 32-bit | `RW` | `0x00000000` | Device Directory Table Pointer [63:32] |
| `IPSR` | `0x0054` | 32-bit | `W1C` | `0x00000000` | Interrupt Pending Status Register (Bit0: CIP, Bit1: FIP, Bit2: PMIP, Bit3: PIP) |
| `FAULT_ADDR_LO` | `0x0060` | 32-bit | `RO` | `0x00000000` | Last faulting IOVA [31:0] |
| `FAULT_ADDR_HI` | `0x0064` | 32-bit | `RO` | `0x00000000` | Last faulting IOVA [63:32] |
| `TLB_IOVA_BASE` | `0x0100` | 32-bit | `RW` | `0x00000000` | Direct Translation Entry IOVA Base (4KB aligned) for fast Pre-RTL TLM remap |
| `TLB_PA_BASE` | `0x0104` | 32-bit | `RW` | `0x00000000` | Direct Translation Entry PA Base (4KB aligned) |
| `TLB_SIZE` | `0x0108` | 32-bit | `RW` | `0x00000000` | Direct Translation Window Size in bytes |
| `TLB_CTRL` | `0x010C` | 32-bit | `RW` | `0x00000000` | Bit0: ENTRY_VALID; Bit1: WRITE_ALLOW; Bit2: READ_ALLOW |
