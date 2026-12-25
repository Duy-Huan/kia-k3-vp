#include "k3x_test_harness.h"
#include "k3x_registers.h"
#include "peripherals/lsio_custom/k3x_lsio_custom.h"

using namespace k3x;
using namespace k3x::regs::lsio_custom;

TEST(K3xLsioCustomUnit, PwmI2sIrRxEspiCanFdAndUsbCtrl) {
    k3x::test::peripheral_harness tb("tb");
    vcml::generic::bus bus("bus");
    k3x_pwm pwm("pwm");
    k3x_i2s i2s("i2s");
    k3x_ir_rx ir("ir");
    k3x_espi espi("espi");
    k3x_canfd can("can");
    k3x_usb_ctrl usb("usb");

    tb.clk_src.clk.bind(bus.clk);
    tb.clk_src.clk.bind(pwm.clk);
    tb.clk_src.clk.bind(i2s.clk);
    tb.clk_src.clk.bind(ir.clk);
    tb.clk_src.clk.bind(espi.clk);
    tb.clk_src.clk.bind(can.clk);
    tb.clk_src.clk.bind(usb.clk);
    tb.rst_src.rst.bind(bus.rst);
    tb.rst_src.rst.bind(pwm.rst);
    tb.rst_src.rst.bind(i2s.rst);
    tb.rst_src.rst.bind(ir.rst);
    tb.rst_src.rst.bind(espi.rst);
    tb.rst_src.rst.bind(can.rst);
    tb.rst_src.rst.bind(usb.rst);

    bus.bind(tb.out);
    bus.bind(pwm.in, 0x0000, 0x0FFF);
    bus.bind(i2s.in, 0x1000, 0x1FFF);
    bus.bind(ir.in, 0x2000, 0x2FFF);
    bus.bind(espi.in, 0x3000, 0x3FFF);
    bus.bind(can.in, 0x4000, 0x4FFF);
    bus.bind(usb.in, 0x5000, 0x5FFF);

    pwm.irq.bind(tb.irq_in[0]);
    i2s.irq.bind(tb.irq_in[1]);
    ir.irq.bind(tb.irq_in[2]);
    espi.irq.bind(tb.irq_in[3]);
    can.irq.bind(tb.irq_in[4]);
    usb.irq.bind(tb.irq_in[5]);

    k3x::test::run_in_sc_thread([&]() {
        // PWM
        tb.wr(PWM_CFG_OFFSET, 0x80000004U);
        EXPECT_EQ(tb.rd(PWM_CFG_OFFSET), 0x80000004U);
        tb.wr(PWM_ENABLE_OFFSET, 0xFFFFFU);
        tb.wr(PWM_DUTY_0_OFFSET, 0x00640032U);
        EXPECT_EQ(tb.rd(PWM_DUTY_0_OFFSET), 0x00640032U);

        // I2S
        tb.wr(0x1000U + I2S_IER_OFFSET, 1U);
        EXPECT_EQ(tb.rd(0x1000U + I2S_IER_OFFSET), 1U);
        tb.wr(0x1000U + I2S_TXDATA_OFFSET, 0x12345678U);
        EXPECT_EQ(tb.rd(0x1000U + I2S_STAT_OFFSET), (1U << 16) | 1U);

        // IR-RX frame injection -> IRQ
        tb.wr(0x2000U + IR_CTRL_OFFSET, 0x3U); // EN | IRQ_EN
        EXPECT_EQ(tb.rd(0x2000U + IR_CTRL_OFFSET), 0x3U);
        tb.wr(0x2000U + IR_RX_CODE_OFFSET, 0x00FF6897U);
        EXPECT_TRUE(tb.irq_in[2].read());
        EXPECT_EQ(tb.rd(0x2000U + IR_RX_CODE_OFFSET), 0x00FF6897U);
        EXPECT_FALSE(tb.irq_in[2].read()); // cleared on read

        // eSPI virtual wire -> IRQ
        EXPECT_EQ(tb.rd(0x3000U + ESPI_CTRL_OFFSET), 1U);
        tb.wr(0x3000U + ESPI_CTRL_OFFSET, 1U);
        tb.wr(0x3000U + ESPI_VW_DATA_OFFSET, 0xA5U);
        EXPECT_TRUE(tb.irq_in[3].read());
        EXPECT_EQ(tb.rd(0x3000U + ESPI_VW_DATA_OFFSET), 0xA5U);
        EXPECT_FALSE(tb.irq_in[3].read());

        // CAN-FD loopback
        tb.wr(0x4000U + CAN_CTRL_OFFSET, 0x90U); // FDOE | TEST_LOOPBACK
        EXPECT_EQ(tb.rd(0x4000U + CAN_CTRL_OFFSET), 0x90U);
        tb.wr(0x4000U + CAN_TX_ID_OFFSET, 0x123U);
        EXPECT_EQ(tb.rd(0x4000U + CAN_TX_ID_OFFSET), 0x123U);
        tb.wr(0x4000U + CAN_TX_DATA_OFFSET, 0xDEADBEEFU);
        EXPECT_TRUE(tb.irq_in[4].read());
        EXPECT_EQ(tb.rd(0x4000U + CAN_RX_ID_OFFSET), 0x123U);
        EXPECT_EQ(tb.rd(0x4000U + CAN_RX_DATA_OFFSET), 0xDEADBEEFU);
        EXPECT_FALSE(tb.irq_in[4].read());

        // USB xHCI/EHCI run/stop/reset
        EXPECT_EQ(tb.rd(0x5000U + USB_CAPLENGTH_OFFSET), USB_CAPLENGTH_RESET);
        EXPECT_EQ(tb.rd(0x5000U + USB_USBSTS_OFFSET), 1U); // Halted
        tb.wr(0x5000U + USB_USBCMD_OFFSET, 1U);            // RUN
        EXPECT_EQ(tb.rd(0x5000U + USB_USBSTS_OFFSET), 0U);
        tb.wr(0x5000U + USB_USBSTS_OFFSET, 0x8U); // W1C EINT
        EXPECT_EQ(tb.rd(0x5000U + USB_USBSTS_OFFSET), 0U);
        tb.wr(0x5000U + USB_USBCMD_OFFSET, 2U); // HCRST (self-clearing, halts controller)
        EXPECT_EQ(tb.rd(0x5000U + USB_USBCMD_OFFSET), 0U);
        EXPECT_EQ(tb.rd(0x5000U + USB_USBSTS_OFFSET), 1U);

        tb.pulse_reset();
        EXPECT_EQ(tb.rd(PWM_ENABLE_OFFSET), 0U);
    });
}

K3X_SC_GTEST_MAIN()
