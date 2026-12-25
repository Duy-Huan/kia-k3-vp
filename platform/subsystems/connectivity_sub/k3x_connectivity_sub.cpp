#include "k3x_connectivity_sub.h"

namespace k3x {

using namespace k3x::memmap;

k3x_connectivity_sub::k3x_connectivity_sub(const sc_core::sc_module_name& nm)
    : vcml::component(nm), emmc("emmc"), emmc_card("emmc_card"), ufs("ufs"), qspi("qspi"),
      qspi_xip("qspi_xip", QSPI_XIP_SIZE, true), gmacs("gmac", 3), usb2("usb2") {
    clk.bind(emmc.clk);
    clk.bind(emmc_card.clk);
    clk.bind(ufs.clk);
    clk.bind(qspi.clk);
    clk.bind(qspi_xip.clk);
    clk.bind(usb2.clk);

    rst.bind(emmc.rst);
    rst.bind(emmc_card.rst);
    rst.bind(ufs.rst);
    rst.bind(qspi.rst);
    rst.bind(qspi_xip.rst);
    rst.bind(usb2.rst);

    emmc.sd_out.bind(emmc_card.sd_in);
    emmc.out.stub();

    for (size_t i = 0; i < gmacs.size(); ++i) {
        clk.bind(gmacs[i].clk);
        rst.bind(gmacs[i].rst);
    }
}

void k3x_connectivity_sub::bind_to_bus(vcml::generic::bus& fabrix) {
    fabrix.bind(qspi_xip.in, QSPI_XIP_BASE, QSPI_XIP_END);
    fabrix.bind(emmc.in, EMMC_BASE, EMMC_END);
    fabrix.bind(ufs.in, UFS_BASE, UFS_END);
    fabrix.bind(qspi.in, QSPI_BASE, QSPI_END);
    fabrix.bind(gmacs[0].in, GMAC0_BASE, GMAC0_END);
    fabrix.bind(gmacs[1].in, GMAC1_BASE, GMAC1_END);
    fabrix.bind(gmacs[2].in, GMAC2_BASE, GMAC2_END);
    fabrix.bind(usb2.in, USB2_HOST_BASE, USB2_HOST_END);
}

} // namespace k3x
