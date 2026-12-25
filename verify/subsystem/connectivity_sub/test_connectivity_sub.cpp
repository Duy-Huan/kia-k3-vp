#include "k3x_test_harness.h"
#include "k3x_memory_map.h"
#include "k3x_registers.h"
#include "subsystems/connectivity_sub/k3x_connectivity_sub.h"

using namespace k3x;
using namespace k3x::memmap;

TEST(K3xConnectivitySubsystem, EmmcUfsQspiGmacTsnAndUsb2) {
    k3x::test::peripheral_harness tb("tb");
    vcml::generic::bus bus("bus");
    k3x_connectivity_sub sub("conn");

    tb.clk_src.clk.bind(bus.clk);
    tb.clk_src.clk.bind(sub.clk);
    tb.rst_src.rst.bind(bus.rst);
    tb.rst_src.rst.bind(sub.rst);

    bus.bind(tb.out);
    sub.bind_to_bus(bus);
    sub.emmc.irq.stub();
    sub.ufs.irq.stub();
    sub.qspi.irq.stub();
    sub.usb2.irq.stub();
    for (size_t i = 0; i < sub.gmacs.size(); ++i) {
        sub.gmacs[i].irq.stub();
    }

    k3x::test::run_in_sc_thread([&]() {
        EXPECT_EQ(tb.rd(UFS_BASE + regs::ufs_qspi::UFS_VER_OFFSET), regs::ufs_qspi::UFS_VER_RESET);
        EXPECT_EQ(tb.rd(QSPI_BASE + regs::ufs_qspi::QSPI_FCTRL_OFFSET),
                  regs::ufs_qspi::QSPI_FCTRL_RESET);
        EXPECT_EQ(tb.rd(GMAC0_BASE + regs::tsn_gmac::MAC_VERSION_OFFSET),
                  regs::tsn_gmac::MAC_VERSION_RESET);
        EXPECT_EQ(tb.rd(GMAC1_BASE + regs::tsn_gmac::MAC_VERSION_OFFSET),
                  regs::tsn_gmac::MAC_VERSION_RESET);
        EXPECT_EQ(tb.rd(GMAC2_BASE + regs::tsn_gmac::MAC_VERSION_OFFSET),
                  regs::tsn_gmac::MAC_VERSION_RESET);
        EXPECT_EQ(tb.rd(USB2_HOST_BASE + regs::lsio_custom::USB_CAPLENGTH_OFFSET),
                  regs::lsio_custom::USB_CAPLENGTH_RESET);

        uint32_t xip_word = 0;
        EXPECT_TRUE(tb.read32(QSPI_XIP_BASE, xip_word));
    });
}

K3X_SC_GTEST_MAIN()
