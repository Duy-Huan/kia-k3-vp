#include "k3x_test_harness.h"
#include "k3x_registers.h"
#include "peripherals/pmu/k3x_pmu.h"

using namespace k3x;
using namespace k3x::regs::pmu;

TEST(K3xPmuUnit, PowerDomainsPllThermalAndSp805Watchdog) {
    k3x::test::peripheral_harness tb("tb");
    k3x_pmu dut("pmu");

    tb.clk_src.clk.bind(dut.clk);
    tb.rst_src.rst.bind(dut.rst);
    tb.out.bind(dut.in);
    dut.pll_clk_out.bind(tb.clk_mon);
    dut.sw_rst_out.bind(tb.rst_mon);
    dut.irq_pmu.bind(tb.irq_in[0]);
    dut.irq_tsens.bind(tb.irq_in[1]);
    dut.irq_wdog.bind(tb.irq_in[2]);

    k3x::test::run_in_sc_thread([&]() {
        EXPECT_EQ(tb.rd(PWR_CTRL_OFFSET), PWR_CTRL_RESET);
        EXPECT_EQ(tb.rd(PWR_STAT_OFFSET), PWR_STAT_RESET);
        EXPECT_EQ(tb.rd(PLL_STAT_OFFSET), PLL_STAT_RESET);
        EXPECT_EQ(tb.rd(TSENS_DATA_OFFSET), TSENS_DATA_RESET);
        EXPECT_EQ(tb.rd(TSENS_THRESH_OFFSET), TSENS_THRESH_RESET);
        EXPECT_EQ(tb.rd(RST_CAUSE_OFFSET), RST_CAUSE_RESET);

        tb.wr(PWR_CTRL_OFFSET, 0x1FU);
        EXPECT_EQ(tb.rd(PWR_STAT_OFFSET), 0x1FU);
        EXPECT_TRUE(tb.irq_in[0].read());
        tb.wr(PMU_IRQ_STAT_OFFSET, 0x2U);
        EXPECT_FALSE(tb.irq_in[0].read());

        tb.wr(PLL_CFG_OFFSET, 50U);
        EXPECT_EQ(tb.rd(PLL_CFG_OFFSET), 50U);
        EXPECT_NEAR(static_cast<double>(tb.clk_mon.get_hz()), 1200.0 * vcml::MHz, 1.0 * vcml::MHz);
        tb.wr(PLL_CFG_OFFSET, 0U);
        EXPECT_NEAR(static_cast<double>(tb.clk_mon.get_hz()), 24.0 * vcml::MHz, 0.1 * vcml::MHz);

        tb.wr(RST_CTRL_OFFSET, 0x1U);
        EXPECT_EQ(tb.rd(RST_CAUSE_OFFSET) & 0x2U, 0x2U);
        tb.wr(RST_CAUSE_OFFSET, 0x3U);
        EXPECT_EQ(tb.rd(RST_CAUSE_OFFSET), 0x0U);

        tb.wr(TSENS_CTRL_OFFSET, 0x1U);
        EXPECT_EQ(tb.rd(TSENS_CTRL_OFFSET), 0x1U);
        tb.wr(TSENS_THRESH_OFFSET, 85U);
        tb.wr(TSENS_DATA_OFFSET, 90U);
        EXPECT_TRUE(tb.irq_in[1].read());
        EXPECT_EQ(tb.rd(PMU_IRQ_STAT_OFFSET) & 0x1U, 0x1U);
        tb.wr(TSENS_DATA_OFFSET, 50U);
        tb.wr(PMU_IRQ_STAT_OFFSET, 0x1U);
        EXPECT_FALSE(tb.irq_in[1].read());

        tb.wr(WDOG_LOCK_OFFSET, 0x1234U);
        EXPECT_EQ(tb.rd(WDOG_LOCK_OFFSET), 1U);
        tb.wr(WDOG_LOAD_OFFSET, 10U);
        EXPECT_EQ(tb.rd(WDOG_LOAD_OFFSET), WDOG_LOAD_RESET);

        tb.wr(WDOG_LOCK_OFFSET, 0x1ACCE551U);
        EXPECT_EQ(tb.rd(WDOG_LOCK_OFFSET), 0U);
        tb.wr(WDOG_LOAD_OFFSET, 100U);
        tb.wr(WDOG_CTRL_OFFSET, 0x1U);
        EXPECT_EQ(tb.rd(WDOG_CTRL_OFFSET), 0x1U);
        sc_core::wait(2, sc_core::SC_US);
        EXPECT_TRUE(tb.irq_in[2].read());
        EXPECT_EQ(tb.rd(WDOG_RIS_OFFSET), 1U);

        tb.wr(WDOG_INTCLR_OFFSET, 1U);
        EXPECT_FALSE(tb.irq_in[2].read());
        EXPECT_EQ(tb.rd(WDOG_RIS_OFFSET), 0U);

        tb.wr(WDOG_CTRL_OFFSET, 0U);
        tb.pulse_reset();
        EXPECT_EQ(tb.rd(PWR_CTRL_OFFSET), PWR_CTRL_RESET);
    });
}

K3X_SC_GTEST_MAIN()
