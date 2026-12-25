#include "k3x_test_harness.h"
#include "k3x_registers.h"
#include "peripherals/phy_stubs/k3x_phy_stubs.h"

using namespace k3x;
using namespace k3x::regs::phy_and_mm_stubs;

TEST(K3xPhyStubsUnit, DdrSerdesUsb3DisplayReadyAndMux) {
    k3x::test::peripheral_harness tb("tb");
    k3x_phy_stubs dut("phy_stubs");

    tb.clk_src.clk.bind(dut.clk);
    tb.rst_src.rst.bind(dut.rst);
    tb.out.bind(dut.in);

    k3x::test::run_in_sc_thread([&]() {
        EXPECT_EQ(tb.rd(DDR_PHY_STAT_OFFSET), DDR_PHY_STAT_RESET);
        EXPECT_EQ(tb.rd(SERDES_MUX_CFG_OFFSET), SERDES_MUX_CFG_RESET);
        EXPECT_EQ(tb.rd(SERDES_PHY_STAT_OFFSET), SERDES_PHY_STAT_RESET);
        EXPECT_EQ(tb.rd(USB3_PHY_STAT_OFFSET), USB3_PHY_STAT_RESET);
        EXPECT_EQ(tb.rd(DISP_PHY_STAT_OFFSET), DISP_PHY_STAT_RESET);

        tb.wr(DDR_PHY_CTRL_OFFSET, 0x1U);
        EXPECT_EQ(tb.rd(DDR_PHY_CTRL_OFFSET), 0x1U);
        tb.wr(SERDES_MUX_CFG_OFFSET, 0x0FU);
        EXPECT_EQ(tb.rd(SERDES_MUX_CFG_OFFSET), 0x0FU);
        EXPECT_EQ(tb.rd(SERDES_PHY_STAT_OFFSET), 0x10FU); // PLL_LOCK | lane mask

        tb.pulse_reset();
        EXPECT_EQ(tb.rd(SERDES_MUX_CFG_OFFSET), SERDES_MUX_CFG_RESET);
    });
}

K3X_SC_GTEST_MAIN()
