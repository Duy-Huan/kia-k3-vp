#include "k3x_sysctl_sub.h"
#include "k3x_irq_map.h"

namespace k3x {

using namespace k3x::memmap;
using namespace k3x::irqmap;

k3x_sysctl_sub::k3x_sysctl_sub(const sc_core::sc_module_name& nm)
    : vcml::component(nm), aplic_m("aplic_m", AP_NUM_HARTS), aplic_s("aplic_s", AP_NUM_HARTS),
      imsic_m("imsic_m", AP_NUM_HARTS), imsic_s("imsic_s", AP_NUM_HARTS), clint("clint"),
      pmu("pmu"), rtc("rtc"), mailbox("mailbox"), spinlock("spinlock"), dma("dma"),
      ciphers("ciphers") {
    clk.bind(aplic_m.clk);
    clk.bind(aplic_s.clk);
    clk.bind(imsic_m.clk);
    clk.bind(imsic_s.clk);
    clk.bind(clint.clk);
    clk.bind(pmu.clk);
    clk.bind(rtc.clk);
    clk.bind(mailbox.clk);
    clk.bind(spinlock.clk);
    clk.bind(dma.clk);
    clk.bind(ciphers.clk);

    rst.bind(aplic_m.rst);
    rst.bind(aplic_s.rst);
    rst.bind(imsic_m.rst);
    rst.bind(imsic_s.rst);
    rst.bind(clint.rst);
    rst.bind(pmu.rst);
    rst.bind(rtc.rst);
    rst.bind(mailbox.rst);
    rst.bind(spinlock.rst);
    rst.bind(dma.rst);
    rst.bind(ciphers.rst);

    // APLIC -> IMSIC MSI link
    aplic_m.msi_out.bind(imsic_m.in_msi);
    aplic_s.msi_out.bind(imsic_s.in_msi);

    // Internal system control IRQs into APLIC-M
    mailbox.irq_ap.bind(aplic_m.irq_in[AP_IRQ_SYSCTL_MAILBOX_AP]);
    dma.irq.bind(aplic_m.irq_in[AP_IRQ_SYSCTL_DMA]);
    pmu.irq_wdog.bind(aplic_m.irq_in[AP_IRQ_SYSCTL_WDOG]);
    pmu.irq_pmu.bind(aplic_m.irq_in[AP_IRQ_SYSCTL_PMU]);
    pmu.irq_tsens.bind(aplic_m.irq_in[AP_IRQ_SYSCTL_TSENSOR]);
    ciphers.irq.bind(aplic_m.irq_in[AP_IRQ_SYSCTL_CIPHERS]);
    pmu.pll_clk_out.stub();
    pmu.sw_rst_out.stub();
}

void k3x_sysctl_sub::bind_to_bus(vcml::generic::bus& fabrix) {
    fabrix.bind(dma.dma_out);
    fabrix.bind(ciphers.dma_out);
    fabrix.bind(aplic_m.in, AIA_APLIC_M_BASE, AIA_APLIC_M_END);
    fabrix.bind(aplic_s.in, AIA_APLIC_S_BASE, AIA_APLIC_S_END);
    fabrix.bind(imsic_m.in, AIA_IMSIC_M_BASE, AIA_IMSIC_M_END);
    fabrix.bind(imsic_s.in, AIA_IMSIC_S_BASE, AIA_IMSIC_S_END);
    fabrix.bind(clint.in, CLINT_AP_BASE, CLINT_AP_END);
    fabrix.bind(pmu.in, PMU_BASE, PMU_END);
    fabrix.bind(rtc.in, RTC_BASE, RTC_END);
    fabrix.bind(mailbox.in, MAILBOX_BASE, MAILBOX_END);
    fabrix.bind(spinlock.in, SPINLOCK_BASE, SPINLOCK_END);
    fabrix.bind(dma.in, SYSTEM_DMA_BASE, SYSTEM_DMA_END);
    fabrix.bind(ciphers.in, CIPHERS_BASE, CIPHERS_END);
}

} // namespace k3x
