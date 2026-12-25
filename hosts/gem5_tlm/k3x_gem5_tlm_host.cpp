#include "k3x_gem5_tlm_host.h"
#include "k3x_memory_map.h"
#include "k3x_registers.h"
#include <iostream>

namespace k3x {

k3x_gem5_tlm_host::k3x_gem5_tlm_host(const sc_core::sc_module_name& nm, size_t cores)
    : k3x_cpu_host(nm), config_ini("config_ini", ""),
      coherence_option("coherence_option", "classic"), m_cores(cores) {
    SC_HAS_PROCESS(k3x_gem5_tlm_host);
    SC_THREAD(bridge_thread);
}

size_t k3x_gem5_tlm_host::num_cores() const {
    return m_cores;
}

const char* k3x_gem5_tlm_host::backend_name() const {
    return "GEM5_TLM_BRIDGE";
}

void k3x_gem5_tlm_host::reset_cores() {}

void k3x_gem5_tlm_host::gpio_notify(const vcml::gpio_target_socket& socket) {
    (void)socket;
}

void k3x_gem5_tlm_host::bridge_thread() {
    wait(1, sc_core::SC_US);
    if (m_cores == 6) {
        // Verify TLM-2.0 MMIO path into VCML k3x_soc (Gem5ToTlmBridge64 domain)
        uint32_t mbox_ver = 0;
        uint32_t iommu_cap = 0;
        data.readw(memmap::MAILBOX_BASE + regs::mailbox::VERSION_ID_OFFSET, mbox_ver);
        data.readw(memmap::IOMMU_BASE + regs::iommu::CAPABILITIES_LO_OFFSET, iommu_cap);
        std::cout << "[gem5-tlm] Gem5ToTlmBridge64 active | coherence=" << coherence_option.get()
                  << " | MAILBOX_VER=0x" << std::hex << mbox_ver << " | IOMMU_CAP=0x" << iommu_cap
                  << std::dec << std::endl;
        sc_core::sc_stop();
    }
}

std::unique_ptr<k3x_cpu_host> create_ap_cpu_host(const sc_core::sc_module_name& nm) {
    return std::make_unique<k3x_gem5_tlm_host>(nm, 6);
}

std::unique_ptr<k3x_cpu_host> create_rt24_cpu_host(const sc_core::sc_module_name& nm) {
    return std::make_unique<k3x_gem5_tlm_host>(nm, 1);
}

} // namespace k3x
