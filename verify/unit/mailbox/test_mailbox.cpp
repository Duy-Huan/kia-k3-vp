#include "k3x_test_harness.h"
#include "k3x_registers.h"
#include "peripherals/mailbox/k3x_mailbox.h"

using namespace k3x;
using namespace k3x::regs::mailbox;

TEST(K3xMailboxUnit, DualCoreDoorbellAndW1C) {
    k3x::test::peripheral_harness tb("tb");
    k3x_mailbox dut("mailbox");

    tb.clk_src.clk.bind(dut.clk);
    tb.rst_src.rst.bind(dut.rst);
    tb.out.bind(dut.in);
    dut.irq_ap.bind(tb.irq_in[0]);
    dut.irq_rt.bind(tb.irq_in[1]);

    k3x::test::run_in_sc_thread([&]() {
        // Verify reset values
        EXPECT_EQ(tb.rd(MSG_AP2RT_OFFSET), MSG_AP2RT_RESET);
        EXPECT_EQ(tb.rd(MSG_RT2AP_OFFSET), MSG_RT2AP_RESET);
        EXPECT_EQ(tb.rd(IRQ_STAT_OFFSET), IRQ_STAT_RESET);
        EXPECT_EQ(tb.rd(IRQ_MASK_OFFSET), IRQ_MASK_RESET);
        EXPECT_EQ(tb.rd(VERSION_ID_OFFSET), VERSION_ID_RESET);
        EXPECT_FALSE(tb.irq_in[0].read());
        EXPECT_FALSE(tb.irq_in[1].read());

        // AP -> RT24 message + doorbell
        tb.wr(MSG_AP2RT_OFFSET, 0xCAFEBABEU);
        tb.wr(AP2RT_DATA0_OFFSET, 0x11223344U);
        EXPECT_EQ(tb.rd(MSG_AP2RT_OFFSET), 0xCAFEBABEU);
        EXPECT_EQ(tb.rd(AP2RT_DATA0_OFFSET), 0x11223344U);
        tb.wr(DOORBELL_OFFSET, 0x1U);
        EXPECT_EQ(tb.rd(IRQ_STAT_OFFSET), 0x1U);
        EXPECT_TRUE(tb.irq_in[1].read());
        EXPECT_FALSE(tb.irq_in[0].read());

        // RT24 -> AP message + doorbell
        tb.wr(MSG_RT2AP_OFFSET, 0xDEADBEEFU);
        tb.wr(RT2AP_DATA0_OFFSET, 0x55667788U);
        EXPECT_EQ(tb.rd(MSG_RT2AP_OFFSET), 0xDEADBEEFU);
        EXPECT_EQ(tb.rd(RT2AP_DATA0_OFFSET), 0x55667788U);
        tb.wr(DOORBELL_OFFSET, 0x2U);
        EXPECT_EQ(tb.rd(IRQ_STAT_OFFSET), 0x3U);
        EXPECT_TRUE(tb.irq_in[0].read());
        EXPECT_TRUE(tb.irq_in[1].read());

        // Masking suppresses IRQ line without clearing status
        tb.wr(IRQ_MASK_OFFSET, 0x1U);
        EXPECT_FALSE(tb.irq_in[0].read());
        EXPECT_TRUE(tb.irq_in[1].read());
        tb.wr(IRQ_MASK_OFFSET, 0x3U);
        EXPECT_TRUE(tb.irq_in[0].read());

        // W1C individually
        tb.wr(IRQ_STAT_OFFSET, 0x1U);
        EXPECT_EQ(tb.rd(IRQ_STAT_OFFSET), 0x2U);
        EXPECT_FALSE(tb.irq_in[1].read());
        EXPECT_TRUE(tb.irq_in[0].read());

        tb.wr(IRQ_STAT_OFFSET, 0x2U);
        EXPECT_EQ(tb.rd(IRQ_STAT_OFFSET), 0x0U);
        EXPECT_FALSE(tb.irq_in[0].read());

        // Reset behavior
        tb.wr(DOORBELL_OFFSET, 0x3U);
        tb.pulse_reset();
        EXPECT_EQ(tb.rd(IRQ_STAT_OFFSET), 0x0U);
        EXPECT_FALSE(tb.irq_in[0].read());
        EXPECT_FALSE(tb.irq_in[1].read());
    });
}

K3X_SC_GTEST_MAIN()
