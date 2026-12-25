#include "k3x_test_harness.h"
#include "k3x_registers.h"
#include "peripherals/ufs_qspi/k3x_ufs_qspi.h"

using namespace k3x;
using namespace k3x::regs::ufs_qspi;

TEST(K3xUfsQspiUnit, UfshciLinkStartupDoorbellAndQspiFifo) {
    k3x::test::peripheral_harness tb("tb");
    vcml::generic::bus bus("bus");
    k3x_ufs_ctrl ufs("ufs");
    k3x_qspi qspi("qspi");

    tb.clk_src.clk.bind(bus.clk);
    tb.clk_src.clk.bind(ufs.clk);
    tb.clk_src.clk.bind(qspi.clk);
    tb.rst_src.rst.bind(bus.rst);
    tb.rst_src.rst.bind(ufs.rst);
    tb.rst_src.rst.bind(qspi.rst);

    bus.bind(tb.out);
    bus.bind(ufs.in, 0x0000, 0x3FFF);
    bus.bind(qspi.in, 0x4000, 0x4FFF);
    ufs.irq.bind(tb.irq_in[0]);
    qspi.irq.bind(tb.irq_in[1]);

    k3x::test::run_in_sc_thread([&]() {
        // UFS 2.2 UFSHCI capability & enable
        EXPECT_EQ(tb.rd(UFS_CAP_OFFSET), UFS_CAP_RESET);
        EXPECT_EQ(tb.rd(UFS_VER_OFFSET), UFS_VER_RESET);
        EXPECT_EQ(tb.rd(UFS_HCS_OFFSET), UFS_HCS_RESET);

        tb.wr(UFS_HCE_OFFSET, 1U);
        tb.wr(UFS_IE_OFFSET, 0x401U); // UTRCS | UCCS
        EXPECT_EQ(tb.rd(UFS_IE_OFFSET), 0x401U);
        tb.wr(UFS_UICCMD_OFFSET, 0x16U); // DME_LINKSTARTUP
        EXPECT_EQ(tb.rd(UFS_UICCMD_OFFSET), 0x16U);
        EXPECT_TRUE(tb.irq_in[0].read());
        EXPECT_EQ(tb.rd(UFS_IS_OFFSET) & 0x400U, 0x400U);
        tb.wr(UFS_IS_OFFSET, 0x400U);
        EXPECT_FALSE(tb.irq_in[0].read());

        // UTP Transfer Request Doorbell completes immediately & raises UTRCS
        tb.wr(UFS_UTRLBA_OFFSET, 0x80100000U);
        EXPECT_EQ(tb.rd(UFS_UTRLBA_OFFSET), 0x80100000U);
        tb.wr(UFS_UTRLDBR_OFFSET, 0x1U);
        EXPECT_EQ(tb.rd(UFS_UTRLDBR_OFFSET), 0x0U);
        EXPECT_TRUE(tb.irq_in[0].read());
        EXPECT_EQ(tb.rd(UFS_IS_OFFSET) & 0x1U, 0x1U);
        tb.wr(UFS_IS_OFFSET, 0x1U);
        EXPECT_FALSE(tb.irq_in[0].read());

        // QSPI JEDEC ID command (0x9F) & FIFO round-trip
        const uint64_t qb = 0x4000U;
        EXPECT_EQ(tb.rd(qb + QSPI_SCKDIV_OFFSET), QSPI_SCKDIV_RESET);
        EXPECT_EQ(tb.rd(qb + QSPI_FCTRL_OFFSET), QSPI_FCTRL_RESET);
        EXPECT_EQ(tb.rd(qb + QSPI_RXDATA_OFFSET), 0x80000000U); // EMPTY

        tb.wr(qb + QSPI_SCKDIV_OFFSET, 4U);
        EXPECT_EQ(tb.rd(qb + QSPI_SCKDIV_OFFSET), 4U);
        tb.wr(qb + QSPI_FCTRL_OFFSET, 1U);
        tb.wr(qb + QSPI_CSMODE_OFFSET, 2U); // HOLD
        EXPECT_EQ(tb.rd(qb + QSPI_CSMODE_OFFSET), 2U);
        tb.wr(qb + QSPI_TXDATA_OFFSET, 0x9FU); // RDID command -> pushes 0xEF,0x40,0x18
        EXPECT_EQ(tb.rd(qb + QSPI_RXDATA_OFFSET), 0xEFU);
        EXPECT_EQ(tb.rd(qb + QSPI_RXDATA_OFFSET), 0x40U);
        EXPECT_EQ(tb.rd(qb + QSPI_RXDATA_OFFSET), 0x18U);
        EXPECT_EQ(tb.rd(qb + QSPI_RXDATA_OFFSET), 0x80000000U);

        // Non-RDID byte echoes inverted status byte
        tb.wr(qb + QSPI_TXDATA_OFFSET, 0x05U);
        EXPECT_EQ(tb.rd(qb + QSPI_RXDATA_OFFSET), 0x00U);

        tb.pulse_reset();
        EXPECT_EQ(tb.rd(UFS_HCE_OFFSET), 0U);
    });
}

K3X_SC_GTEST_MAIN()
