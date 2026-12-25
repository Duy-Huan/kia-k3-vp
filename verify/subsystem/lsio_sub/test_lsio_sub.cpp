#include "k3x_test_harness.h"
#include "k3x_memory_map.h"
#include "k3x_registers.h"
#include "subsystems/lsio_sub/k3x_lsio_sub.h"

using namespace k3x;
using namespace k3x::memmap;

TEST(K3xLsioSubsystem, ApbBridgeUartGpioCanPwmI2sIrEspi) {
    k3x::test::peripheral_harness tb("tb");
    vcml::generic::bus bus("bus");
    k3x_lsio_sub sub("lsio");

    tb.clk_src.clk.bind(bus.clk);
    tb.clk_src.clk.bind(sub.clk);
    tb.rst_src.rst.bind(bus.rst);
    tb.rst_src.rst.bind(sub.rst);
    bus.bind(tb.out);
    sub.bind_to_bus(bus);
    for (size_t i = 0; i < sub.uarts.size(); ++i) {
        sub.uarts[i].irq.stub();
    }
    sub.spi0.irq.stub();
    sub.i2c0.irq.stub();
    sub.sdio0.irq.stub();
    sub.sdio1.irq.stub();
    sub.i2s.irq.stub();
    sub.pwm.irq.stub();
    sub.ir_rx.irq.stub();
    sub.cans[0].irq.bind(tb.irq_in[18]);
    sub.espi.irq.bind(tb.irq_in[25]);

    k3x::test::run_in_sc_thread([&]() {
        uint32_t uart_val = 0;
        EXPECT_TRUE(tb.read32(LSIO_BASE_BASE + UART0_OFFSET, uart_val));

        tb.wr(LSIO_BASE_BASE + CAN0_4_OFFSET + regs::lsio_custom::CAN_CTRL_OFFSET, 0x90U);
        tb.wr(LSIO_BASE_BASE + CAN0_4_OFFSET + regs::lsio_custom::CAN_TX_ID_OFFSET, 0x321U);
        tb.wr(LSIO_BASE_BASE + CAN0_4_OFFSET + regs::lsio_custom::CAN_TX_DATA_OFFSET, 0x55AA1234U);
        EXPECT_TRUE(tb.irq_in[18].read());
        EXPECT_EQ(tb.rd(LSIO_BASE_BASE + CAN0_4_OFFSET + regs::lsio_custom::CAN_RX_DATA_OFFSET),
                  0x55AA1234U);

        tb.wr(LSIO_BASE_BASE + PWM0_19_OFFSET + regs::lsio_custom::PWM_ENABLE_OFFSET, 0x3U);
        EXPECT_EQ(tb.rd(LSIO_BASE_BASE + PWM0_19_OFFSET + regs::lsio_custom::PWM_ENABLE_OFFSET),
                  0x3U);
        tb.wr(LSIO_BASE_BASE + I2S0_5_OFFSET + regs::lsio_custom::I2S_IER_OFFSET, 1U);
        tb.wr(LSIO_BASE_BASE + I2S0_5_OFFSET + regs::lsio_custom::I2S_TXDATA_OFFSET, 0x77U);
        EXPECT_EQ(tb.rd(LSIO_BASE_BASE + I2S0_5_OFFSET + regs::lsio_custom::I2S_STAT_OFFSET),
                  (1U << 16) | 1U);
        tb.wr(LSIO_BASE_BASE + ESPI_OFFSET + regs::lsio_custom::ESPI_VW_DATA_OFFSET, 0x99U);
        EXPECT_TRUE(tb.irq_in[25].read());
        EXPECT_EQ(tb.rd(LSIO_BASE_BASE + ESPI_OFFSET + regs::lsio_custom::ESPI_VW_DATA_OFFSET),
                  0x99U);
    });
}

K3X_SC_GTEST_MAIN()
