#pragma once
// Standard Ref: Golden Spec k3x_mailbox + ARM MHUv2 Doorbell Architecture

#include "k3x_registers.h"
#include <vcml.h>

namespace k3x {

class k3x_mailbox : public vcml::peripheral {
public:
    vcml::reg<vcml::u32> msg_ap2rt;
    vcml::reg<vcml::u32> msg_rt2ap;
    vcml::reg<vcml::u32> doorbell;
    vcml::reg<vcml::u32> irq_stat;
    vcml::reg<vcml::u32> irq_mask;
    vcml::reg<vcml::u32> ap2rt_data0;
    vcml::reg<vcml::u32> rt2ap_data0;
    vcml::reg<vcml::u32> version_id;

    vcml::tlm_target_socket in;
    vcml::gpio_initiator_socket irq_ap;
    vcml::gpio_initiator_socket irq_rt;

    explicit k3x_mailbox(const sc_core::sc_module_name& nm);
    ~k3x_mailbox() override = default;

    void reset() override;

private:
    void write_doorbell(vcml::u32 val);
    void write_irq_stat(vcml::u32 val);
    void write_irq_mask(vcml::u32 val);
    void update_irqs();
};

} // namespace k3x
