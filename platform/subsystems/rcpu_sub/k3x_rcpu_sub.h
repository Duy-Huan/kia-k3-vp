#pragma once

#include "k3x_memory_map.h"
#include "peripherals/lsio_custom/k3x_lsio_custom.h"
#include "peripherals/tsn_gmac/k3x_tsn_gmac.h"
#include <vcml.h>

namespace k3x {

class k3x_rcpu_sub : public vcml::component {
public:
    vcml::generic::bus local_bus;

    vcml::generic::memory sram;
    vcml::riscv::plic plic;
    vcml::riscv::clint clint;
    sc_core::sc_vector<vcml::serial::uart16550> uarts;
    vcml::gpio::mmgpio gpio;
    vcml::i2c::oci2c i2c0;
    vcml::spi::ocspi spi0;
    sc_core::sc_vector<k3x_canfd> cans;
    k3x_tsn_gmac gmac;
    k3x_pwm r_pwm;

    explicit k3x_rcpu_sub(const sc_core::sc_module_name& nm);
    ~k3x_rcpu_sub() override = default;

    void bind_to_bus(vcml::generic::bus& fabrix);
};

} // namespace k3x
