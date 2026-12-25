#include "k3x_test_harness.h"
#include "k3x_registers.h"
#include "peripherals/spinlock/k3x_spinlock.h"

using namespace k3x;
using namespace k3x::regs::spinlock;

TEST(K3xSpinlockUnit, LockOnReadUnlockOnWriteAndSoftReset) {
    k3x::test::peripheral_harness tb("tb");
    k3x_spinlock dut("spinlock");

    tb.clk_src.clk.bind(dut.clk);
    tb.rst_src.rst.bind(dut.rst);
    tb.out.bind(dut.in);

    k3x::test::run_in_sc_thread([&]() {
        EXPECT_EQ(tb.rd(SYSSTATUS_OFFSET), (32U << 16) | 1U);
        EXPECT_EQ(tb.rd(LOCK_STATE_OFFSET), 0U);

        // Acquire lock 0: first read returns 0 (acquired), second read returns 1 (already taken)
        EXPECT_EQ(tb.rd(LOCK_0_31_OFFSET), 0U);
        EXPECT_EQ(tb.rd(LOCK_STATE_OFFSET), 1U);
        EXPECT_EQ(tb.rd(LOCK_0_31_OFFSET), 1U);

        // Writing non-zero keeps lock taken; writing 0 releases it
        tb.wr(LOCK_0_31_OFFSET, 1U);
        EXPECT_EQ(tb.rd(LOCK_STATE_OFFSET), 1U);
        tb.wr(LOCK_0_31_OFFSET, 0U);
        EXPECT_EQ(tb.rd(LOCK_STATE_OFFSET), 0U);
        EXPECT_EQ(tb.rd(LOCK_0_31_OFFSET), 0U);

        // Acquire lock 31 and test soft reset releases all locks
        EXPECT_EQ(tb.rd(LOCK_0_31_OFFSET + 31U * 4U), 0U);
        EXPECT_EQ(tb.rd(LOCK_STATE_OFFSET), (1U << 0) | (1U << 31));
        tb.wr(SYSCONFIG_OFFSET, 0x2U); // SOFTRESET
        EXPECT_EQ(tb.rd(SYSCONFIG_OFFSET), 0x0U);
        EXPECT_EQ(tb.rd(LOCK_STATE_OFFSET), 0x0U);

        // Hardware reset also clears locks
        EXPECT_EQ(tb.rd(LOCK_0_31_OFFSET + 4U), 0U);
        tb.pulse_reset();
        EXPECT_EQ(tb.rd(LOCK_STATE_OFFSET), 0x0U);
    });
}

K3X_SC_GTEST_MAIN()
