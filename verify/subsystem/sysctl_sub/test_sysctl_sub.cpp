#include "k3x_test_harness.h"
#include "k3x_memory_map.h"
#include "k3x_registers.h"
#include "subsystems/sysctl_sub/k3x_sysctl_sub.h"

using namespace k3x;
using namespace k3x::memmap;

TEST(K3xSysctlSubsystem, AllControlPeripheralsAndDmaCiphersRouting) {
    k3x::test::peripheral_harness tb("tb");
    vcml::generic::bus bus("bus");
    vcml::generic::memory ram("ram", 64 * vcml::KiB);
    k3x_sysctl_sub sub("sysctl");

    tb.clk_src.clk.bind(bus.clk);
    tb.clk_src.clk.bind(ram.clk);
    tb.clk_src.clk.bind(sub.clk);
    tb.rst_src.rst.bind(bus.rst);
    tb.rst_src.rst.bind(ram.rst);
    tb.rst_src.rst.bind(sub.rst);

    bus.bind(tb.out);
    bus.bind(ram.in, INT_SRAM_BASE, INT_SRAM_BASE + 0xFFFF);
    sub.bind_to_bus(bus);
    for (size_t h = 0; h < 6; ++h) {
        sub.aplic_m.irq_out[h].bind(tb.irq_in[h]);
    }
    sub.mailbox.irq_rt.bind(tb.irq_in[10]);

    k3x::test::run_in_sc_thread([&]() {
        EXPECT_EQ(tb.rd(MAILBOX_BASE + regs::mailbox::VERSION_ID_OFFSET),
                  regs::mailbox::VERSION_ID_RESET);
        EXPECT_EQ(tb.rd(SPINLOCK_BASE + regs::spinlock::SYSSTATUS_OFFSET), (32U << 16) | 1U);
        EXPECT_EQ(tb.rd(PMU_BASE + regs::pmu::PLL_STAT_OFFSET), regs::pmu::PLL_STAT_RESET);
        EXPECT_EQ(tb.rd(AIA_APLIC_M_BASE + regs::aia::DOMAINCFG_OFFSET),
                  regs::aia::DOMAINCFG_RESET);

        tb.wr(INT_SRAM_BASE, 0xCAFE1111U);
        tb.wr(SYSTEM_DMA_BASE + regs::dma::CH0_SRC_LO_OFFSET, static_cast<uint32_t>(INT_SRAM_BASE));
        tb.wr(SYSTEM_DMA_BASE + regs::dma::CH0_DST_LO_OFFSET,
              static_cast<uint32_t>(INT_SRAM_BASE + 0x100));
        tb.wr(SYSTEM_DMA_BASE + regs::dma::CH0_LEN_OFFSET, 4U);
        tb.wr(SYSTEM_DMA_BASE + regs::dma::CH0_CTRL_OFFSET, 0x3U);
        EXPECT_EQ(tb.rd(INT_SRAM_BASE + 0x100), 0xCAFE1111U);
        tb.wr(SYSTEM_DMA_BASE + regs::dma::IRQ_STAT_OFFSET, 0x1U);

        tb.wr(MAILBOX_BASE + regs::mailbox::DOORBELL_OFFSET, 0x1U);
        EXPECT_TRUE(tb.irq_in[10].read());
        tb.wr(MAILBOX_BASE + regs::mailbox::IRQ_STAT_OFFSET, 0x1U);
        EXPECT_FALSE(tb.irq_in[10].read());
    });
}

K3X_SC_GTEST_MAIN()
