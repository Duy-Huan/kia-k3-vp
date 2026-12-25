# High Speed I/O (HSIO) Subsystem

Encapsulated in `platform/subsystems/hsio_sub/`:

- **RISC-V IOMMU (`k3x_iommu`):** IOVA → PA TLM proxy with bypass & translation windows (`0x1A00_0000`).
- **PCIe 3.0 Root Complex (`vcml::pci::root`):** ECAM at `0x2000_0000`, MMIO32 at `0x5000_0000`, MSI → IMSIC.
- **USB 3.0 xHCI (`k3x_usb_ctrl`)** at `0x1A02_0000`.
- **UCIe 64GB/s Chiplet Bridge (`k3x_ucie_bridge`)** at `0x4000_0000` (loopback & remote die forwarding).
- **PHY Stubs (`k3x_phy_stubs`)** at `0x1A10_0000` (DDR, 8-lane SerDes, USB3, MIPI/eDP).
