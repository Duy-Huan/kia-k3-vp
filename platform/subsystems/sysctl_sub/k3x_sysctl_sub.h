#pragma once

#include "k3x_memory_map.h"
#include "peripherals/aia/k3x_aia.h"
#include "peripherals/ciphers/k3x_ciphers.h"
#include "peripherals/dma/k3x_dma.h"
#include "peripherals/mailbox/k3x_mailbox.h"
#include "peripherals/pmu/k3x_pmu.h"
#include "peripherals/spinlock/k3x_spinlock.h"
#include <vcml.h>

namespace k3x {

class k3x_sysctl_sub : public vcml::component {
public:
    k3x_aplic aplic_m;
    k3x_aplic aplic_s;
    k3x_imsic imsic_m;
    k3x_imsic imsic_s;
    vcml::riscv::clint clint;
    k3x_pmu pmu;
    vcml::timers::rtc1742 rtc;
    k3x_mailbox mailbox;
    k3x_spinlock spinlock;
    k3x_dma dma;
    k3x_ciphers ciphers;

    explicit k3x_sysctl_sub(const sc_core::sc_module_name& nm);
    ~k3x_sysctl_sub() override = default;

    void bind_to_bus(vcml::generic::bus& fabrix);
};

} // namespace k3x
