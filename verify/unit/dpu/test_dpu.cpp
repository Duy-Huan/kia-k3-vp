#include "k3x_test_harness.h"
#include "k3x_registers.h"
#include "peripherals/dpu/k3x_dpu.h"

using namespace k3x;
using namespace k3x::regs::dpu;

TEST(K3xDpuUnit, FramebufferScanoutVsyncAndError) {
    k3x::test::peripheral_harness tb("tb");
    k3x_dpu dut("dpu0");
    vcml::generic::bus bus("bus");
    vcml::generic::memory vram("vram", 64 * vcml::KiB);

    tb.clk_src.clk.bind(dut.clk);
    tb.clk_src.clk.bind(bus.clk);
    tb.clk_src.clk.bind(vram.clk);
    tb.rst_src.rst.bind(dut.rst);
    tb.rst_src.rst.bind(bus.rst);
    tb.rst_src.rst.bind(vram.rst);

    bus.bind(tb.out);
    bus.bind(dut.dma_out);
    bus.bind(dut.in, 0x00000000, 0x00003FFF);
    bus.bind(vram.in, 0x00010000, 0x0001FFFF);
    dut.irq.bind(tb.irq_in[0]);

    k3x::test::run_in_sc_thread([&]() {
        EXPECT_EQ(tb.rd(WIDTH_OFFSET), WIDTH_RESET);
        EXPECT_EQ(tb.rd(HEIGHT_OFFSET), HEIGHT_RESET);
        EXPECT_EQ(tb.rd(FRAME_CNT_OFFSET), 0U);

        // Seed small 4x4 framebuffer in VRAM
        uint32_t pixels[16];
        for (int i = 0; i < 16; ++i) {
            pixels[i] = 0xFF001100U + i;
        }
        ASSERT_EQ(tb.out.write(0x00010000, pixels, sizeof(pixels)), tlm::TLM_OK_RESPONSE);

        tb.wr(WIDTH_OFFSET, 4U);
        tb.wr(HEIGHT_OFFSET, 4U);
        tb.wr(STRIDE_OFFSET, 16U);
        tb.wr(FB_ADDR_LO_OFFSET, 0x00010000U);
        tb.wr(FB_ADDR_HI_OFFSET, 0U);
        tb.wr(CTRL_OFFSET, 0x3U); // DPU_EN | VSYNC_IRQ_EN
        EXPECT_EQ(tb.rd(CTRL_OFFSET), 0x3U);
        EXPECT_EQ(tb.rd(STRIDE_OFFSET), 16U);
        EXPECT_EQ(tb.rd(FB_ADDR_LO_OFFSET), 0x00010000U);
        EXPECT_EQ(tb.rd(FB_ADDR_HI_OFFSET), 0U);

        // Deterministic trigger scanout
        tb.wr(TRIGGER_SCAN_OFFSET, 1U);
        EXPECT_EQ(tb.rd(FRAME_CNT_OFFSET), 1U);
        EXPECT_EQ(tb.rd(IRQ_STAT_OFFSET), 0x1U);
        EXPECT_TRUE(tb.irq_in[0].read());
        EXPECT_EQ(dut.last_checksum(), 0xFF001100U ^ 0xFF00110FU);

        // Clear VSYNC IRQ
        tb.wr(IRQ_STAT_OFFSET, 0x1U);
        EXPECT_FALSE(tb.irq_in[0].read());

        // DMA bus error when framebuffer points to unmapped memory
        tb.wr(FB_ADDR_LO_OFFSET, 0xF0000000U);
        tb.wr(TRIGGER_SCAN_OFFSET, 1U);
        EXPECT_EQ(tb.rd(IRQ_STAT_OFFSET) & 0x2U, 0x2U);
        EXPECT_TRUE(tb.irq_in[0].read());
        tb.wr(IRQ_STAT_OFFSET, 0x2U);
        EXPECT_FALSE(tb.irq_in[0].read());

        // Disabled DPU scanout is a no-op
        tb.wr(CTRL_OFFSET, 0x0U);
        tb.wr(TRIGGER_SCAN_OFFSET, 1U);
        EXPECT_EQ(tb.rd(FRAME_CNT_OFFSET), 1U);

        tb.pulse_reset();
        EXPECT_EQ(tb.rd(FRAME_CNT_OFFSET), 0U);
    });
}

K3X_SC_GTEST_MAIN()
