#include "k3x_lsio_sub.h"

namespace k3x {

using namespace k3x::memmap;

k3x_lsio_sub::k3x_lsio_sub(const sc_core::sc_module_name& nm)
    : vcml::component(nm), apb_bus("apb_bus"), uarts("uart", 11), spi0("spi0"), i2c0("i2c0"),
      sdio0("sdio0"), sdio1("sdio1"), cans("can", 5), gpios("gpio", 5), i2s("i2s"), pwm("pwm"),
      ir_rx("ir_rx"), espi("espi") {
    clk.bind(apb_bus.clk);
    rst.bind(apb_bus.rst);

    for (size_t i = 0; i < uarts.size(); ++i) {
        clk.bind(uarts[i].clk);
        rst.bind(uarts[i].rst);
        vcml::u64 off = UART0_OFFSET + i * 0x1000ULL;
        apb_bus.bind(uarts[i].in, off, off + 0xFFFULL);
        uarts[i].serial_tx.stub();
        uarts[i].serial_rx.stub();
    }

    clk.bind(spi0.clk);
    rst.bind(spi0.rst);
    apb_bus.bind(spi0.in, SPI0_3_OFFSET, SPI0_3_OFFSET + 0xFFFULL);

    clk.bind(i2c0.clk);
    rst.bind(i2c0.rst);
    apb_bus.bind(i2c0.in, I2C0_6_OFFSET, I2C0_6_OFFSET + 0xFFFULL);

    clk.bind(sdio0.clk);
    rst.bind(sdio0.rst);
    apb_bus.bind(sdio0.in, SDIO0_1_OFFSET, SDIO0_1_OFFSET + 0xFFFULL);
    sdio0.out.stub();
    sdio0.sd_out.stub();

    clk.bind(sdio1.clk);
    rst.bind(sdio1.rst);
    apb_bus.bind(sdio1.in, SDIO0_1_OFFSET + 0x1000ULL, SDIO0_1_OFFSET + 0x1FFFULL);
    sdio1.out.stub();
    sdio1.sd_out.stub();

    spi0.spi_out.stub();
    i2c0.i2c.stub();

    for (size_t i = 0; i < cans.size(); ++i) {
        clk.bind(cans[i].clk);
        rst.bind(cans[i].rst);
        vcml::u64 off = CAN0_4_OFFSET + i * 0x1000ULL;
        apb_bus.bind(cans[i].in, off, off + 0xFFFULL);
        if (i > 0) {
            cans[i].irq.stub();
        }
    }

    for (size_t i = 0; i < gpios.size(); ++i) {
        clk.bind(gpios[i].clk);
        rst.bind(gpios[i].rst);
        vcml::u64 off = GPIO_BANKS_OFFSET + i * 0x1000ULL;
        apb_bus.bind(gpios[i].in, off, off + 0xFFFULL);
    }

    clk.bind(i2s.clk);
    rst.bind(i2s.rst);
    apb_bus.bind(i2s.in, I2S0_5_OFFSET, I2S0_5_OFFSET + I2S0_5_SIZE - 1);

    clk.bind(pwm.clk);
    rst.bind(pwm.rst);
    apb_bus.bind(pwm.in, PWM0_19_OFFSET, PWM0_19_OFFSET + PWM0_19_SIZE - 1);

    clk.bind(ir_rx.clk);
    rst.bind(ir_rx.rst);
    apb_bus.bind(ir_rx.in, IR_RX0_1_OFFSET, IR_RX0_1_OFFSET + IR_RX0_1_SIZE - 1);

    clk.bind(espi.clk);
    rst.bind(espi.rst);
    apb_bus.bind(espi.in, ESPI_OFFSET, ESPI_OFFSET + ESPI_SIZE - 1);
}

void k3x_lsio_sub::bind_to_bus(vcml::generic::bus& fabrix) {
    fabrix.bind(apb_bus.in[0], LSIO_BASE_BASE, LSIO_BASE_END);
}

} // namespace k3x
