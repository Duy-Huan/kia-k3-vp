#pragma once

#include "k3x_memory_map.h"
#include "peripherals/lsio_custom/k3x_lsio_custom.h"
#include <vcml.h>

namespace k3x {

class k3x_lsio_sub : public vcml::component {
public:
    vcml::generic::bus apb_bus;

    sc_core::sc_vector<vcml::serial::uart16550> uarts;
    vcml::spi::ocspi spi0;
    vcml::i2c::oci2c i2c0;
    vcml::sd::sdhci sdio0;
    vcml::sd::sdhci sdio1;
    sc_core::sc_vector<k3x_canfd> cans;
    sc_core::sc_vector<vcml::gpio::mmgpio> gpios;
    k3x_i2s i2s;
    k3x_pwm pwm;
    k3x_ir_rx ir_rx;
    k3x_espi espi;

    explicit k3x_lsio_sub(const sc_core::sc_module_name& nm);
    ~k3x_lsio_sub() override = default;

    void bind_to_bus(vcml::generic::bus& fabrix);
};

} // namespace k3x
