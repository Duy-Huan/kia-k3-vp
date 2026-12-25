#include "k3x_qemu_rp_host.h"
#include "k3x_memory_map.h"
#include "k3x_registers.h"
#include <iostream>
#include "remote-port-tlm.h"
#include "remote-port-tlm-memory-master.h"

namespace k3x {

k3x_qemu_rp_host::k3x_qemu_rp_host(const sc_core::sc_module_name& nm, size_t cores)
    : k3x_cpu_host(nm), rp_socket("rp_socket", ""), standalone_smoke("standalone_smoke", true),
      m_cores(cores) {
    if (!rp_socket.get().empty()) {
        m_rp = std::make_unique<remoteport_tlm>("rp_tlm", -1, rp_socket.get().c_str());
        m_rp_master = std::make_unique<remoteport_tlm_memory_master>("rp_master");
        m_rp->register_dev(0, m_rp_master.get());
    }
    SC_HAS_PROCESS(k3x_qemu_rp_host);
    SC_THREAD(smoke_thread);
}

k3x_qemu_rp_host::~k3x_qemu_rp_host() = default;

size_t k3x_qemu_rp_host::num_cores() const {
    return m_cores;
}

const char* k3x_qemu_rp_host::backend_name() const {
    return "QEMU_REMOTE_PORT";
}

void k3x_qemu_rp_host::reset_cores() {}

void k3x_qemu_rp_host::gpio_notify(const vcml::gpio_target_socket& socket) {
    (void)socket;
}

void k3x_qemu_rp_host::smoke_thread() {
    if (!standalone_smoke || !rp_socket.get().empty()) {
        return;
    }
    wait(1, sc_core::SC_US);
    if (m_cores == 6) {
        uint32_t ver = 0;
        data.readw(memmap::MAILBOX_BASE + regs::mailbox::VERSION_ID_OFFSET, ver);
        std::cout << "[qemu-rp] libsystemctlm-soc Remote-Port bridge initialized | MAILBOX_VER=0x"
                  << std::hex << ver << std::dec << std::endl;
        sc_core::sc_stop();
    }
}

std::unique_ptr<k3x_cpu_host> create_ap_cpu_host(const sc_core::sc_module_name& nm) {
    return std::make_unique<k3x_qemu_rp_host>(nm, 6);
}

std::unique_ptr<k3x_cpu_host> create_rt24_cpu_host(const sc_core::sc_module_name& nm) {
    return std::make_unique<k3x_qemu_rp_host>(nm, 1);
}

} // namespace k3x
