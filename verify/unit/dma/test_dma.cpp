#include "k3x_test_harness.h"
#include "k3x_registers.h"
#include "peripherals/dma/k3x_dma.h"

using namespace k3x;
using namespace k3x::regs::dma;

TEST(K3xDmaUnit, MemoryCopyFillErrorAndIrq) {
    k3x::test::peripheral_harness tb("tb");
    k3x_dma dut("dma");
    vcml::generic::bus bus("bus");
    vcml::generic::memory ram("ram", 64 * vcml::KiB);

    tb.clk_src.clk.bind(dut.clk);
    tb.clk_src.clk.bind(bus.clk);
    tb.clk_src.clk.bind(ram.clk);
    tb.rst_src.rst.bind(dut.rst);
    tb.rst_src.rst.bind(bus.rst);
    tb.rst_src.rst.bind(ram.rst);

    bus.bind(tb.out);
    bus.bind(dut.dma_out);
    bus.bind(dut.in, 0x00000000, 0x00000FFF);
    bus.bind(ram.in, 0x00010000, 0x0001FFFF);
    dut.irq.bind(tb.irq_in[0]);

    k3x::test::run_in_sc_thread([&]() {
        // Populate source buffer in RAM
        uint32_t src_data[4] = {0x11223344U, 0x55667788U, 0x99AABBCCU, 0xDDEEFF00U};
        ASSERT_EQ(tb.out.write(0x00010000, src_data, sizeof(src_data)), tlm::TLM_OK_RESPONSE);

        // Reset state
        EXPECT_EQ(tb.rd(GLOBAL_CTRL_OFFSET), GLOBAL_CTRL_RESET);
        EXPECT_FALSE(tb.irq_in[0].read());

        // Configure Channel 0 copy (16 bytes: 0x10000 -> 0x10100)
        tb.wr(CH0_SRC_LO_OFFSET, 0x00010000U);
        tb.wr(CH0_SRC_HI_OFFSET, 0x0U);
        tb.wr(CH0_DST_LO_OFFSET, 0x00010100U);
        tb.wr(CH0_DST_HI_OFFSET, 0x0U);
        tb.wr(CH0_LEN_OFFSET, 16U);
        tb.wr(CH0_CTRL_OFFSET, 0x3U); // START | IRQ_EN

        EXPECT_EQ(tb.rd(CH0_SRC_LO_OFFSET), 0x00010000U);
        EXPECT_EQ(tb.rd(CH0_SRC_HI_OFFSET), 0x0U);
        EXPECT_EQ(tb.rd(CH0_DST_LO_OFFSET), 0x00010100U);
        EXPECT_EQ(tb.rd(CH0_DST_HI_OFFSET), 0x0U);
        EXPECT_EQ(tb.rd(CH0_LEN_OFFSET), 16U);
        EXPECT_EQ(tb.rd(CH0_CTRL_OFFSET), 0x3U);
        EXPECT_TRUE(tb.irq_in[0].read());
        EXPECT_EQ(tb.rd(IRQ_STAT_OFFSET), 0x1U);
        EXPECT_EQ(tb.rd(CH0_STAT_OFFSET), 0x2U); // DONE
        EXPECT_EQ(tb.rd(CH0_XFER_CNT_OFFSET), 16U);

        uint32_t dst_data[4] = {};
        ASSERT_EQ(tb.out.read(0x00010100, dst_data, sizeof(dst_data)), tlm::TLM_OK_RESPONSE);
        for (int i = 0; i < 4; ++i) {
            EXPECT_EQ(dst_data[i], src_data[i]);
        }

        // Mask/unmask IRQ via IRQ_MASK & clear IRQ via W1C
        tb.wr(IRQ_MASK_OFFSET, 0x0U);
        EXPECT_FALSE(tb.irq_in[0].read());
        tb.wr(IRQ_MASK_OFFSET, 0xFFU);
        EXPECT_TRUE(tb.irq_in[0].read());
        tb.wr(IRQ_STAT_OFFSET, 0x1U);
        EXPECT_FALSE(tb.irq_in[0].read());

        // Test Channel 1 FILL mode (fills pattern from SRC_LO into DST)
        const uint64_t ch1 = 0x40U;
        tb.wr(CH0_SRC_LO_OFFSET + ch1, 0xA5A5A5A5U);
        tb.wr(CH0_DST_LO_OFFSET + ch1, 0x00010200U);
        tb.wr(CH0_LEN_OFFSET + ch1, 8U);
        tb.wr(CH0_CTRL_OFFSET + ch1, 0x7U); // START | IRQ_EN | FILL
        EXPECT_EQ(tb.rd(0x00010200U), 0xA5A5A5A5U);
        EXPECT_EQ(tb.rd(0x00010204U), 0xA5A5A5A5U);
        tb.wr(IRQ_STAT_OFFSET, 0x2U);

        // Test unmapped address error handling -> ERR bit + IRQ_STAT[4]
        tb.wr(CH0_SRC_LO_OFFSET, 0xF0000000U);
        tb.wr(CH0_DST_LO_OFFSET, 0x00010300U);
        tb.wr(CH0_LEN_OFFSET, 4U);
        tb.wr(CH0_CTRL_OFFSET, 0x3U);
        EXPECT_EQ(tb.rd(CH0_STAT_OFFSET), 0x4U); // ERR
        EXPECT_EQ(tb.rd(IRQ_STAT_OFFSET) & (1U << 4), (1U << 4));
        tb.wr(IRQ_STAT_OFFSET, (1U << 4));

        // Test zero-length and disabled DMA no-op
        tb.wr(CH0_LEN_OFFSET, 0U);
        tb.wr(CH0_CTRL_OFFSET, 0x3U);
        tb.wr(GLOBAL_CTRL_OFFSET, 0x0U); // disable DMA
        tb.wr(CH0_LEN_OFFSET, 4U);
        tb.wr(CH0_CTRL_OFFSET, 0x3U);
        EXPECT_FALSE(tb.irq_in[0].read());

        // Soft reset via GLOBAL_CTRL bit 1
        tb.wr(GLOBAL_CTRL_OFFSET, 0x3U);
        EXPECT_EQ(tb.rd(GLOBAL_CTRL_OFFSET), 0x1U);
        EXPECT_EQ(tb.rd(IRQ_MASK_OFFSET), IRQ_MASK_RESET);
    });
}

K3X_SC_GTEST_MAIN()
