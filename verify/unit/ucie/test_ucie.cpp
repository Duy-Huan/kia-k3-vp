#include "k3x_test_harness.h"
#include "k3x_registers.h"
#include "peripherals/ucie/k3x_ucie.h"

using namespace k3x;
using namespace k3x::regs::ucie;

TEST(K3xUcieUnit, LoopbackApertureForwardingAndDoorbell) {
    k3x::test::peripheral_harness tb("tb");
    vcml::generic::bus bus("bus");
    vcml::generic::memory remote_die_ram("remote_die_ram", 64 * vcml::KiB);
    k3x_ucie_bridge dut("ucie");

    tb.clk_src.clk.bind(bus.clk);
    tb.clk_src.clk.bind(remote_die_ram.clk);
    tb.clk_src.clk.bind(dut.clk);
    tb.rst_src.rst.bind(bus.rst);
    tb.rst_src.rst.bind(remote_die_ram.rst);
    tb.rst_src.rst.bind(dut.rst);

    bus.bind(tb.out);
    bus.bind(dut.in, 0x00000000, 0x00000FFF);
    bus.bind(dut.aperture_in, 0x00010000, 0x0001FFFF);
    dut.peer_out.bind(remote_die_ram.in);
    dut.irq.bind(tb.irq_in[0]);

    k3x::test::run_in_sc_thread([&]() {
        EXPECT_EQ(tb.rd(LINK_CTRL_OFFSET), LINK_CTRL_RESET);
        EXPECT_EQ(tb.rd(LINK_STAT_OFFSET), LINK_STAT_RESET);
        EXPECT_EQ(tb.rd(TX_COUNT_OFFSET), 0U);

        // Forward write/read across aperture to remote die memory with REMOTE_BASE offset
        tb.wr(REMOTE_BASE_OFFSET, 0x00001000U);
        EXPECT_EQ(tb.rd(REMOTE_BASE_OFFSET), 0x00001000U);
        tb.wr(0x00010004U, 0xBEEFCAFEU);
        EXPECT_EQ(tb.rd(0x00010004U), 0xBEEFCAFEU);
        EXPECT_EQ(tb.rd(TX_COUNT_OFFSET), 2U);

        // Loopback mode (single-die self test)
        tb.wr(LINK_CTRL_OFFSET, 0x3U); // LINK_EN | LOOPBACK
        tb.wr(0x00010008U, 0x13579BDFU);
        EXPECT_EQ(tb.rd(0x00010008U), 0x13579BDFU);

        // Link down returns address error on aperture
        tb.wr(LINK_CTRL_OFFSET, 0x0U);
        uint32_t v = 0;
        EXPECT_FALSE(tb.read32(0x00010004U, v));

        // Doorbell IRQ + W1C
        tb.wr(DOORBELL_OFFSET, 1U);
        EXPECT_TRUE(tb.irq_in[0].read());
        EXPECT_EQ(tb.rd(IRQ_STAT_OFFSET), 1U);
        tb.wr(IRQ_STAT_OFFSET, 1U);
        EXPECT_FALSE(tb.irq_in[0].read());

        tb.pulse_reset();
        EXPECT_EQ(tb.rd(TX_COUNT_OFFSET), 0U);
    });
}

K3X_SC_GTEST_MAIN()
