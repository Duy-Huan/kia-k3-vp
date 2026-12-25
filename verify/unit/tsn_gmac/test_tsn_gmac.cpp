#include "k3x_test_harness.h"
#include "k3x_registers.h"
#include "peripherals/tsn_gmac/k3x_tsn_gmac.h"

using namespace k3x;
using namespace k3x::regs::tsn_gmac;

TEST(K3xTsnGmacUnit, LoopbackFrameAndIeee1588PtpClock) {
    k3x::test::peripheral_harness tb("tb");
    k3x_tsn_gmac dut("gmac0");

    tb.clk_src.clk.bind(dut.clk);
    tb.rst_src.rst.bind(dut.rst);
    tb.out.bind(dut.in);
    dut.irq.bind(tb.irq_in[0]);

    k3x::test::run_in_sc_thread([&]() {
        EXPECT_EQ(tb.rd(MAC_VERSION_OFFSET), MAC_VERSION_RESET);
        EXPECT_EQ(tb.rd(PTP_CTRL_OFFSET), PTP_CTRL_RESET);

        // Enable RE | TE | Loopback (LM=bit12) | 1000M (FES=bit14)
        tb.wr(MAC_CONFIG_OFFSET, 0x5003U);
        tb.wr(IRQ_EN_OFFSET, 0x3U);
        EXPECT_EQ(tb.rd(IRQ_EN_OFFSET), 0x3U);
        tb.wr(TSN_TAS_CTRL_OFFSET, 0xFFU);
        EXPECT_EQ(tb.rd(TSN_TAS_CTRL_OFFSET), 0xFFU);

        // TX word loops back into RX FIFO and raises TX_DONE + RX_READY IRQ
        tb.wr(TX_DATA_OFFSET, 0xAABBCCDDU);
        EXPECT_TRUE(tb.irq_in[0].read());
        EXPECT_EQ(tb.rd(IRQ_STAT_OFFSET), 0x3U);
        EXPECT_EQ(tb.rd(FIFO_STAT_OFFSET), (1U << 16) | 1U);
        EXPECT_EQ(tb.rd(RX_DATA_OFFSET), 0xAABBCCDDU);
        EXPECT_EQ(tb.rd(RX_DATA_OFFSET), 0U); // empty read returns 0

        tb.wr(IRQ_STAT_OFFSET, 0x3U);
        EXPECT_FALSE(tb.irq_in[0].read());

        // Advance SystemC time and verify PTP Hardware Clock tracks sc_time_stamp()
        sc_core::wait(1500, sc_core::SC_MS);
        EXPECT_EQ(tb.rd(PTP_SEC_OFFSET), 1U);
        EXPECT_EQ(tb.rd(PTP_NSEC_OFFSET), 500000000U);

        // Disable PTP returns 0
        tb.wr(PTP_CTRL_OFFSET, 0U);
        EXPECT_EQ(tb.rd(PTP_SEC_OFFSET), 0U);
        EXPECT_EQ(tb.rd(PTP_NSEC_OFFSET), 0U);

        tb.pulse_reset();
        EXPECT_EQ(tb.rd(MAC_CONFIG_OFFSET), 0U);
    });
}

K3X_SC_GTEST_MAIN()
