#include "k3x_test_harness.h"
#include "k3x_memory_map.h"
#include "k3x_registers.h"
#include "subsystems/rcpu_sub/k3x_rcpu_sub.h"

using namespace k3x;
using namespace k3x::memmap;

TEST(K3xRcpuSubsystem, AlwaysOnSramUartCanGmacAndWakeup) {
    k3x::test::peripheral_harness tb("tb");
    vcml::generic::bus bus("bus");
    k3x_rcpu_sub sub("rcpu");

    tb.clk_src.clk.bind(bus.clk);
    tb.clk_src.clk.bind(sub.clk);
    tb.rst_src.rst.bind(bus.rst);
    tb.rst_src.rst.bind(sub.rst);

    bus.bind(tb.out);
    sub.bind_to_bus(bus);
    sub.plic.irqt[0].bind(tb.irq_in[0]);

    k3x::test::run_in_sc_thread([&]() {
        tb.wr(RCPU_WINDOW_BASE + RCPU_SRAM_OFFSET + 0x10U, 0x52543234U);
        EXPECT_EQ(tb.rd(RCPU_WINDOW_BASE + RCPU_SRAM_OFFSET + 0x10U), 0x52543234U);

        EXPECT_EQ(tb.rd(RCPU_WINDOW_BASE + RCPU_GMAC_OFFSET + regs::tsn_gmac::MAC_VERSION_OFFSET),
                  regs::tsn_gmac::MAC_VERSION_RESET);
        tb.wr(RCPU_WINDOW_BASE + RCPU_CAN_OFFSET + regs::lsio_custom::CAN_CTRL_OFFSET, 0x90U);
        tb.wr(RCPU_WINDOW_BASE + RCPU_CAN_OFFSET + regs::lsio_custom::CAN_TX_DATA_OFFSET, 0x1122U);
        EXPECT_EQ(tb.rd(RCPU_WINDOW_BASE + RCPU_CAN_OFFSET + regs::lsio_custom::CAN_RX_DATA_OFFSET),
                  0x1122U);

        uint32_t u = 0;
        EXPECT_TRUE(tb.read32(RCPU_WINDOW_BASE + RCPU_UART0_OFFSET, u));
    });
}

K3X_SC_GTEST_MAIN()
