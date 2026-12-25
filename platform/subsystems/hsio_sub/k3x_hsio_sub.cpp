#include "k3x_hsio_sub.h"

namespace k3x {

using namespace k3x::memmap;

k3x_hsio_sub::k3x_hsio_sub(const sc_core::sc_module_name& nm)
    : vcml::component(nm), iommu("iommu"), pcie("pcie"), usb3("usb3"), ucie("ucie"),
      phy_stubs("phy_stubs") {
    clk.bind(iommu.clk);
    clk.bind(pcie.clk);
    clk.bind(usb3.clk);
    clk.bind(ucie.clk);
    clk.bind(phy_stubs.clk);

    rst.bind(iommu.rst);
    rst.bind(pcie.rst);
    rst.bind(usb3.rst);
    rst.bind(ucie.rst);
    rst.bind(phy_stubs.rst);

    pcie.dma_out.bind(iommu.dma_in);
    pcie.irq_a.stub();
    pcie.irq_b.stub();
    pcie.irq_c.stub();
    pcie.irq_d.stub();
    iommu.irq.stub();
    usb3.irq.stub();
    ucie.irq.stub();
    ucie.peer_out.stub();
}

void k3x_hsio_sub::bind_to_bus(vcml::generic::bus& fabrix) {
    fabrix.bind(iommu.dma_out);
    fabrix.bind(iommu.in, IOMMU_BASE, IOMMU_END);
    fabrix.bind(usb3.in, USB3_HSIO_BASE, USB3_HSIO_END);
    fabrix.bind(phy_stubs.in, PHY_STUBS_BASE, PHY_STUBS_END);
    fabrix.bind(pcie.cfg_in, PCIE_ECAM_BASE, PCIE_ECAM_END);
    fabrix.bind(pcie.mmio_in[0], PCIE_MMIO32_BASE, PCIE_MMIO32_END);
    fabrix.bind(ucie.in, UCIE_APERTURE_BASE, UCIE_APERTURE_BASE + 0xFFFULL);
    fabrix.bind(ucie.aperture_in, UCIE_APERTURE_BASE + 0x10000ULL, UCIE_APERTURE_END);
}

} // namespace k3x
