#include "k3x_test_harness.h"
#include "k3x_memory_map.h"
#include "k3x_registers.h"
#include "subsystems/multimedia_sub/k3x_multimedia_sub.h"

using namespace k3x;
using namespace k3x::memmap;

TEST(K3xMultimediaSubsystem, Dpu0Dpu1VpuCsiAndGpu) {
    k3x::test::peripheral_harness tb("tb");
    vcml::generic::bus bus("bus");
    vcml::generic::memory vram("vram", 64 * vcml::KiB);
    k3x_multimedia_sub sub("mm");

    tb.clk_src.clk.bind(bus.clk);
    tb.clk_src.clk.bind(vram.clk);
    tb.clk_src.clk.bind(sub.clk);
    tb.rst_src.rst.bind(bus.rst);
    tb.rst_src.rst.bind(vram.rst);
    tb.rst_src.rst.bind(sub.rst);

    bus.bind(tb.out);
    bus.bind(vram.in, LPDDR_BASE, LPDDR_BASE + 0xFFFF);
    sub.bind_to_bus(bus);
    sub.dpu0.irq.bind(tb.irq_in[0]);
    sub.dpu1.irq.stub();
    sub.vpu_csi.irq_vpu.stub();
    sub.vpu_csi.irq_csi.stub();
    sub.gpu.irq.bind(tb.irq_in[4]);

    k3x::test::run_in_sc_thread([&]() {
        tb.wr(LPDDR_BASE, 0x00FF00FFU);
        tb.wr(DPU0_BASE + regs::dpu::WIDTH_OFFSET, 2U);
        tb.wr(DPU0_BASE + regs::dpu::HEIGHT_OFFSET, 2U);
        tb.wr(DPU0_BASE + regs::dpu::FB_ADDR_LO_OFFSET, static_cast<uint32_t>(LPDDR_BASE));
        tb.wr(DPU0_BASE + regs::dpu::CTRL_OFFSET, 0x3U);
        tb.wr(DPU0_BASE + regs::dpu::TRIGGER_SCAN_OFFSET, 1U);
        EXPECT_TRUE(tb.irq_in[0].read());
        tb.wr(DPU0_BASE + regs::dpu::IRQ_STAT_OFFSET, 1U);

        EXPECT_EQ(tb.rd(GPU_BASE + regs::phy_and_mm_stubs::GPU_ID_OFFSET),
                  regs::phy_and_mm_stubs::GPU_ID_RESET);
        tb.wr(GPU_BASE + regs::phy_and_mm_stubs::GPU_JOB_SUBMIT_OFFSET, 1U);
        EXPECT_TRUE(tb.irq_in[4].read());
        tb.wr(GPU_BASE + regs::phy_and_mm_stubs::GPU_IRQ_STAT_OFFSET, 1U);
    });
}

K3X_SC_GTEST_MAIN()
