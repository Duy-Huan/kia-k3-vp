#include "k3x_mailbox.h"

namespace k3x {

using namespace k3x::regs::mailbox;

k3x_mailbox::k3x_mailbox(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), msg_ap2rt("msg_ap2rt", MSG_AP2RT_OFFSET, MSG_AP2RT_RESET),
      msg_rt2ap("msg_rt2ap", MSG_RT2AP_OFFSET, MSG_RT2AP_RESET),
      doorbell("doorbell", DOORBELL_OFFSET, DOORBELL_RESET),
      irq_stat("irq_stat", IRQ_STAT_OFFSET, IRQ_STAT_RESET),
      irq_mask("irq_mask", IRQ_MASK_OFFSET, IRQ_MASK_RESET),
      ap2rt_data0("ap2rt_data0", AP2RT_DATA0_OFFSET, AP2RT_DATA0_RESET),
      rt2ap_data0("rt2ap_data0", RT2AP_DATA0_OFFSET, RT2AP_DATA0_RESET),
      version_id("version_id", VERSION_ID_OFFSET, VERSION_ID_RESET), in("in"), irq_ap("irq_ap"),
      irq_rt("irq_rt") {
    msg_ap2rt.sync_always();
    msg_ap2rt.allow_read_write();
    msg_rt2ap.sync_always();
    msg_rt2ap.allow_read_write();
    ap2rt_data0.sync_always();
    ap2rt_data0.allow_read_write();
    rt2ap_data0.sync_always();
    rt2ap_data0.allow_read_write();
    version_id.sync_always();
    version_id.allow_read_only();

    doorbell.sync_always();
    doorbell.allow_write_only();
    doorbell.on_write(&k3x_mailbox::write_doorbell);

    irq_stat.sync_always();
    irq_stat.allow_read_write();
    irq_stat.on_write(&k3x_mailbox::write_irq_stat);

    irq_mask.sync_always();
    irq_mask.allow_read_write();
    irq_mask.on_write(&k3x_mailbox::write_irq_mask);
}

void k3x_mailbox::reset() {
    vcml::peripheral::reset();
    update_irqs();
}

void k3x_mailbox::write_doorbell(vcml::u32 val) {
    irq_stat = irq_stat | (val & 0x3U);
    update_irqs();
}

void k3x_mailbox::write_irq_stat(vcml::u32 val) {
    irq_stat = irq_stat & ~(val & 0x3U);
    update_irqs();
}

void k3x_mailbox::write_irq_mask(vcml::u32 val) {
    irq_mask = val & 0x3U;
    update_irqs();
}

void k3x_mailbox::update_irqs() {
    vcml::u32 eff = irq_stat & irq_mask;
    if (irq_rt.is_bound()) {
        irq_rt.write((eff & 0x1U) != 0);
    }
    if (irq_ap.is_bound()) {
        irq_ap.write((eff & 0x2U) != 0);
    }
}

} // namespace k3x
