#include "k3x_soc.h"
#include "k3x_irq_map.h"

namespace k3x {

using namespace k3x::memmap;
using namespace k3x::irqmap;

k3x_soc::k3x_soc(const sc_core::sc_module_name& nm)
    : vcml::system(nm), clk_24m("clk_24m", 24 * vcml::MHz), clk_fabrix("clk_fabrix", 1 * vcml::GHz),
      rst("rst"), fabrix("main_fabrix"), boot_rom("boot_rom", BOOT_ROM_SIZE, true),
      int_sram("int_sram", INT_SRAM_SIZE), tcm_c("tcm_c", TCM_CLUSTER_C_SIZE),
      tcm_d("tcm_d", TCM_CLUSTER_D_SIZE), lpddr("lpddr", LPDDR_SIZE), sysctl("sysctl"),
      lsio("lsio"), conn("conn"), mm("mm"), hsio("hsio"), rcpu("rcpu"),
      m_ap_host(create_ap_cpu_host("ap_clusters")), m_rt24_host(create_rt24_cpu_host("rt24_cpu")) {
    tlm::tlm_global_quantum::instance().set(
        sc_core::sc_time(static_cast<double>(QUANTUM_US), sc_core::SC_US));

    // Clocks & Resets
    clk_fabrix.clk.bind(fabrix.clk);
    clk_fabrix.clk.bind(boot_rom.clk);
    clk_fabrix.clk.bind(int_sram.clk);
    clk_fabrix.clk.bind(tcm_c.clk);
    clk_fabrix.clk.bind(tcm_d.clk);
    clk_fabrix.clk.bind(lpddr.clk);
    clk_fabrix.clk.bind(sysctl.clk);
    clk_fabrix.clk.bind(conn.clk);
    clk_fabrix.clk.bind(mm.clk);
    clk_fabrix.clk.bind(hsio.clk);
    clk_fabrix.clk.bind(m_ap_host->clk);
    clk_24m.clk.bind(lsio.clk);
    clk_24m.clk.bind(rcpu.clk);
    clk_24m.clk.bind(m_rt24_host->clk);

    rst.rst.bind(fabrix.rst);
    rst.rst.bind(boot_rom.rst);
    rst.rst.bind(int_sram.rst);
    rst.rst.bind(tcm_c.rst);
    rst.rst.bind(tcm_d.rst);
    rst.rst.bind(lpddr.rst);
    rst.rst.bind(sysctl.rst);
    rst.rst.bind(lsio.rst);
    rst.rst.bind(conn.rst);
    rst.rst.bind(mm.rst);
    rst.rst.bind(hsio.rst);
    rst.rst.bind(rcpu.rst);
    rst.rst.bind(m_ap_host->rst);
    rst.rst.bind(m_rt24_host->rst);

    // Masters -> Main Fabrix
    fabrix.bind(m_ap_host->data);
    fabrix.bind(m_ap_host->insn);
    fabrix.bind(m_rt24_host->data);
    fabrix.bind(m_rt24_host->insn);

    // Memories (DMI enabled; boot_rom constructed read-only)
    fabrix.bind(boot_rom.in, BOOT_ROM_BASE, BOOT_ROM_END);
    fabrix.bind(int_sram.in, INT_SRAM_BASE, INT_SRAM_END);
    fabrix.bind(tcm_c.in, TCM_CLUSTER_C_BASE, TCM_CLUSTER_C_END);
    fabrix.bind(tcm_d.in, TCM_CLUSTER_D_BASE, TCM_CLUSTER_D_END);
    fabrix.bind(lpddr.in, LPDDR_BASE, LPDDR_END);

    // Subsystems -> Main Fabrix
    sysctl.bind_to_bus(fabrix);
    lsio.bind_to_bus(fabrix);
    conn.bind_to_bus(fabrix);
    mm.bind_to_bus(fabrix);
    hsio.bind_to_bus(fabrix);
    rcpu.bind_to_bus(fabrix);

    // Interrupt Routing (LSIO / Connectivity / Multimedia -> AP AIA APLIC-M)
    for (size_t i = 0; i < 11; ++i) {
        lsio.uarts[i].irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_LSIO_UART0 + i]);
    }
    lsio.spi0.irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_LSIO_SPI0]);
    lsio.i2c0.irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_LSIO_I2C0]);
    lsio.cans[0].irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_LSIO_CAN0]);
    lsio.gpios[0].gpio_out[0].bind(sysctl.aplic_m.irq_in[AP_IRQ_LSIO_GPIO0]);
    lsio.sdio0.irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_LSIO_SDIO0]);
    lsio.sdio1.irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_LSIO_SDIO1]);
    lsio.i2s.irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_LSIO_I2S]);
    lsio.pwm.irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_LSIO_PWM]);
    lsio.ir_rx.irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_LSIO_IR_RX]);
    lsio.espi.irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_LSIO_ESPI]);

    conn.emmc.irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_CONN_EMMC]);
    conn.ufs.irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_CONN_UFS]);
    conn.qspi.irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_CONN_QSPI]);
    conn.usb2.irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_CONN_USB2]);
    conn.gmacs[0].irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_CONN_GMAC0]);
    conn.gmacs[1].irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_CONN_GMAC1]);
    conn.gmacs[2].irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_CONN_GMAC2]);

    mm.dpu0.irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_MM_DPU0_VSYNC]);
    mm.dpu1.irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_MM_DPU1_VSYNC]);
    mm.vpu_csi.irq_vpu.bind(sysctl.aplic_m.irq_in[AP_IRQ_MM_VPU]);
    mm.vpu_csi.irq_csi.bind(sysctl.aplic_m.irq_in[AP_IRQ_MM_CSI]);
    mm.gpu.irq.bind(sysctl.aplic_m.irq_in[AP_IRQ_MM_GPU]);

    // AP & RT24 IRQ targets
    for (size_t h = 0; h < AP_NUM_HARTS; ++h) {
        sysctl.aplic_m.irq_out[h].bind(m_ap_host->irq[h]);
    }
    sysctl.mailbox.irq_rt.bind(rcpu.plic.irqs[RCPU_IRQ_SYSCTL_MAILBOX_RT]);
    rcpu.plic.irqt[0].bind(m_rt24_host->irq[0]);
}

k3x_cpu_host* k3x_soc::ap_host() {
    return m_ap_host.get();
}

k3x_cpu_host* k3x_soc::rt24_host() {
    return m_rt24_host.get();
}

} // namespace k3x
