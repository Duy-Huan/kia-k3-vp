#include "k3x_test_harness.h"
#include "k3x_memory_map.h"
#include "k3x_registers.h"
#include "subsystems/hsio_sub/k3x_hsio_sub.h"

using namespace k3x;
using namespace k3x::memmap;

TEST(K3xHsioSubsystem, IommuPcieUsb3UcieAndPhyStubs) {
    k3x::test::peripheral_harness tb("tb");
    vcml::generic::bus bus("bus");
    vcml::generic::memory ram("ram", 64 * vcml::KiB);
    k3x_hsio_sub sub("hsio");

    tb.clk_src.clk.bind(bus.clk);
    tb.clk_src.clk.bind(ram.clk);
    tb.clk_src.clk.bind(sub.clk);
    tb.rst_src.rst.bind(bus.rst);
    tb.rst_src.rst.bind(ram.rst);
    tb.rst_src.rst.bind(sub.rst);

    bus.bind(tb.out);
    bus.bind(ram.in, LPDDR_BASE, LPDDR_BASE + 0xFFFF);
    sub.bind_to_bus(bus);

    k3x::test::run_in_sc_thread([&]() {
        EXPECT_EQ(tb.rd(IOMMU_BASE + regs::iommu::CAPABILITIES_LO_OFFSET),
                  regs::iommu::CAPABILITIES_LO_RESET);
        EXPECT_EQ(tb.rd(USB3_HSIO_BASE + regs::lsio_custom::USB_CAPLENGTH_OFFSET),
                  regs::lsio_custom::USB_CAPLENGTH_RESET);
        EXPECT_EQ(tb.rd(PHY_STUBS_BASE + regs::phy_and_mm_stubs::DDR_PHY_STAT_OFFSET),
                  regs::phy_and_mm_stubs::DDR_PHY_STAT_RESET);
        EXPECT_EQ(tb.rd(UCIE_APERTURE_BASE + regs::ucie::LINK_STAT_OFFSET),
                  regs::ucie::LINK_STAT_RESET);

        tb.wr(UCIE_APERTURE_BASE + regs::ucie::LINK_CTRL_OFFSET, 0x3U);
        tb.wr(UCIE_APERTURE_BASE + 0x10000U, 0xFACEB00CU);
        EXPECT_EQ(tb.rd(UCIE_APERTURE_BASE + 0x10000U), 0xFACEB00CU);
    });
}

K3X_SC_GTEST_MAIN()
