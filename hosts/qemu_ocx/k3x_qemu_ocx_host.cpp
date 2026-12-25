#include "k3x_qemu_ocx_host.h"
#include "k3x_memory_map.h"
#include "k3x_registers.h"
#include <iostream>

namespace k3x {

k3x_qemu_ocx_host::k3x_qemu_ocx_host(const sc_core::sc_module_name& nm, size_t cores)
    : k3x_cpu_host(nm), elf("elf", ""), gdb_port("gdb_port", 1234), dmi_enable("dmi_enable", true),
      m_cores(cores), m_dmi_ready(false) {
    SC_HAS_PROCESS(k3x_qemu_ocx_host);
    SC_THREAD(run_thread);
}

size_t k3x_qemu_ocx_host::num_cores() const {
    return m_cores;
}

const char* k3x_qemu_ocx_host::backend_name() const {
    return "QEMU_OCX_DMI";
}

void k3x_qemu_ocx_host::reset_cores() {
    m_dmi_ready = false;
}

void k3x_qemu_ocx_host::end_of_elaboration() {
    k3x_cpu_host::end_of_elaboration();
    if (dmi_enable) {
        tlm::tlm_generic_payload tx;
        tlm::tlm_dmi dmi;
        tx.set_command(tlm::TLM_READ_COMMAND);
        tx.set_address(memmap::LPDDR_BASE);
        m_dmi_ready = data->get_direct_mem_ptr(tx, dmi);
    }
}

void k3x_qemu_ocx_host::gpio_notify(const vcml::gpio_target_socket& socket) {
    (void)socket;
}

void k3x_qemu_ocx_host::run_thread() {
    wait(1, sc_core::SC_US);
    if (m_cores == 6) {
        // Verify DMI + MMIO bridge liveness on Option A in-process startup
        uint32_t ver = 0;
        data.readw(memmap::MAILBOX_BASE + regs::mailbox::VERSION_ID_OFFSET, ver);
        uint32_t ddr_stat = 0;
        data.readw(memmap::PHY_STUBS_BASE + regs::phy_and_mm_stubs::DDR_PHY_STAT_OFFSET, ddr_stat);
        std::cout << "[qemu-ocx] AP 6-core DMI=" << (m_dmi_ready ? "ACTIVE" : "OFF")
                  << " MAILBOX_VER=0x" << std::hex << ver << " DDR_PHY_STAT=0x" << ddr_stat
                  << std::dec << std::endl;
        // Write smoke banner to UART0 TX holding register
        const char* msg = "K3X_OPTION_A_OCX_READY\n";
        for (const char* p = msg; *p; ++p) {
            uint8_t ch = static_cast<uint8_t>(*p);
            data.write(memmap::UART0_ABS, &ch, 1);
        }
        sc_core::sc_stop();
    }
}

std::unique_ptr<k3x_cpu_host> create_ap_cpu_host(const sc_core::sc_module_name& nm) {
    return std::make_unique<k3x_qemu_ocx_host>(nm, 6);
}

std::unique_ptr<k3x_cpu_host> create_rt24_cpu_host(const sc_core::sc_module_name& nm) {
    return std::make_unique<k3x_qemu_ocx_host>(nm, 1);
}

} // namespace k3x
