#include "k3x_test_harness.h"
#include "k3x_registers.h"
#include "peripherals/multimedia_stubs/k3x_mm_stubs.h"

using namespace k3x;
using namespace k3x::regs::phy_and_mm_stubs;

TEST(K3xMultimediaStubsUnit, VpuCsiAndGpuJobSubmitIrq) {
    k3x::test::peripheral_harness tb("tb");
    vcml::generic::bus bus("bus");
    k3x_vpu_csi_stub vpu("vpu");
    k3x_gpu_stub gpu("gpu");

    tb.clk_src.clk.bind(bus.clk);
    tb.clk_src.clk.bind(vpu.clk);
    tb.clk_src.clk.bind(gpu.clk);
    tb.rst_src.rst.bind(bus.rst);
    tb.rst_src.rst.bind(vpu.rst);
    tb.rst_src.rst.bind(gpu.rst);

    bus.bind(tb.out);
    bus.bind(vpu.in, 0x0000, 0x0FFF);
    bus.bind(gpu.in, 0x1000, 0x1FFF);
    vpu.irq_vpu.bind(tb.irq_in[0]);
    vpu.irq_csi.bind(tb.irq_in[1]);
    gpu.irq.bind(tb.irq_in[2]);

    k3x::test::run_in_sc_thread([&]() {
        // VPU decode/encode job triggers VPU IRQ
        tb.wr(VPU_CMD_OFFSET, 0x1U);
        EXPECT_TRUE(tb.irq_in[0].read());
        EXPECT_EQ(tb.rd(VPU_IRQ_STAT_OFFSET), 0x1U);
        tb.wr(VPU_IRQ_STAT_OFFSET, 0x1U);
        EXPECT_FALSE(tb.irq_in[0].read());

        // CSI frame inject triggers CSI IRQ
        tb.wr(CSI_INJECT_OFFSET, 0x1U);
        EXPECT_TRUE(tb.irq_in[1].read());
        EXPECT_EQ(tb.rd(VPU_IRQ_STAT_OFFSET), 0x2U);
        tb.wr(VPU_IRQ_STAT_OFFSET, 0x2U);
        EXPECT_FALSE(tb.irq_in[1].read());

        // GPU ID and job submit
        EXPECT_EQ(tb.rd(0x1000U + GPU_ID_OFFSET), GPU_ID_RESET);
        EXPECT_EQ(tb.rd(0x1000U + GPU_JOB_CNT_OFFSET), 0U);
        tb.wr(0x1000U + GPU_JOB_SUBMIT_OFFSET, 42U);
        EXPECT_TRUE(tb.irq_in[2].read());
        EXPECT_EQ(tb.rd(0x1000U + GPU_JOB_CNT_OFFSET), 1U);
        EXPECT_EQ(tb.rd(0x1000U + GPU_IRQ_STAT_OFFSET), 1U);
        tb.wr(0x1000U + GPU_IRQ_STAT_OFFSET, 1U);
        EXPECT_FALSE(tb.irq_in[2].read());

        tb.pulse_reset();
        EXPECT_EQ(tb.rd(0x1000U + GPU_JOB_CNT_OFFSET), 0U);
    });
}

K3X_SC_GTEST_MAIN()
