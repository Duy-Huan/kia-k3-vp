#include "k3x_rcpu_sub.h"
#include "k3x_irq_map.h"

namespace k3x {

using namespace k3x::memmap;
using namespace k3x::irqmap;

k3x_rcpu_sub::k3x_rcpu_sub(const sc_core::sc_module_name& nm)
    : vcml::component(nm), local_bus("local_bus"), sram("rcpu_sram", RCPU_SRAM_SIZE),
      plic("rcpu_plic"), clint("rcpu_clint"), uarts("r_uart", 6), gpio("r_gpio"), i2c0("r_i2c0"),
      spi0("r_spi0"), cans("r_can", 5), gmac("r_gmac"), r_pwm("r_pwm") {
    clk.bind(local_bus.clk);
    clk.bind(sram.clk);
    clk.bind(plic.clk);
    clk.bind(clint.clk);
    clk.bind(gpio.clk);
    clk.bind(i2c0.clk);
    clk.bind(spi0.clk);
    clk.bind(gmac.clk);
    clk.bind(r_pwm.clk);

    rst.bind(local_bus.rst);
    rst.bind(sram.rst);
    rst.bind(plic.rst);
    rst.bind(clint.rst);
    rst.bind(gpio.rst);
    rst.bind(i2c0.rst);
    rst.bind(spi0.rst);
    rst.bind(gmac.rst);
    rst.bind(r_pwm.rst);

    local_bus.bind(sram.in, RCPU_SRAM_OFFSET, RCPU_SRAM_END);
    local_bus.bind(plic.in, RCPU_PLIC_OFFSET, RCPU_PLIC_END);
    local_bus.bind(clint.in, RCPU_CLINT_OFFSET, RCPU_CLINT_END);

    for (size_t i = 0; i < uarts.size(); ++i) {
        clk.bind(uarts[i].clk);
        rst.bind(uarts[i].rst);
        vcml::u64 off = RCPU_UART0_OFFSET + i * 0x1000ULL;
        local_bus.bind(uarts[i].in, off, off + 0xFFFULL);
        uarts[i].serial_tx.stub();
        uarts[i].serial_rx.stub();
    }
    local_bus.bind(gpio.in, RCPU_GPIO_OFFSET, RCPU_GPIO_END);
    local_bus.bind(i2c0.in, RCPU_I2C_OFFSET, RCPU_I2C_OFFSET + 0xFFFULL);
    local_bus.bind(spi0.in, RCPU_SPI_OFFSET, RCPU_SPI_OFFSET + 0xFFFULL);

    for (size_t i = 0; i < cans.size(); ++i) {
        clk.bind(cans[i].clk);
        rst.bind(cans[i].rst);
        vcml::u64 off = RCPU_CAN_OFFSET + i * 0x1000ULL;
        local_bus.bind(cans[i].in, off, off + 0xFFFULL);
    }
    local_bus.bind(gmac.in, RCPU_GMAC_OFFSET, RCPU_GMAC_END);
    local_bus.bind(r_pwm.in, RCPU_MISC_OFFSET, RCPU_MISC_END);

    // Wire RT24 local interrupts to local PLIC & stub secondary/unused ports
    uarts[0].irq.bind(plic.irqs[RCPU_IRQ_RCPU_UART0]);
    for (size_t i = 1; i < uarts.size(); ++i) {
        uarts[i].irq.stub();
    }
    gmac.irq.bind(plic.irqs[RCPU_IRQ_RCPU_GMAC]);
    cans[0].irq.bind(plic.irqs[RCPU_IRQ_RCPU_CAN0]);
    for (size_t i = 1; i < cans.size(); ++i) {
        cans[i].irq.stub();
    }
    spi0.irq.bind(plic.irqs[RCPU_IRQ_RCPU_SPI0]);
    spi0.spi_out.stub();
    i2c0.irq.bind(plic.irqs[RCPU_IRQ_RCPU_I2C0]);
    i2c0.i2c.stub();
    r_pwm.irq.stub();
}

void k3x_rcpu_sub::bind_to_bus(vcml::generic::bus& fabrix) {
    fabrix.bind(local_bus.in[0], RCPU_WINDOW_BASE, RCPU_WINDOW_END);
}

} // namespace k3x
