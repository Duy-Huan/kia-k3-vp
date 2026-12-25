#include "k3x_stub_host.h"
#include <cstring>

namespace k3x {

k3x_stub_host::k3x_stub_host(const sc_core::sc_module_name& nm, size_t cores)
    : k3x_cpu_host(nm), m_cores(cores), m_reset_count(0), m_irq_levels() {}

size_t k3x_stub_host::num_cores() const {
    return m_cores;
}

const char* k3x_stub_host::backend_name() const {
    return "STUB";
}

void k3x_stub_host::reset_cores() {
    ++m_reset_count;
    std::fill(m_irq_levels.begin(), m_irq_levels.end(), false);
}

bool k3x_stub_host::read32(uint64_t addr, uint32_t& val) {
    val = 0;
    return data.readw(addr, val) == tlm::TLM_OK_RESPONSE;
}

bool k3x_stub_host::write32(uint64_t addr, uint32_t val) {
    return data.writew(addr, val) == tlm::TLM_OK_RESPONSE;
}

bool k3x_stub_host::read_buf(uint64_t addr, void* dst, size_t len) {
    return data.read(addr, dst, len) == tlm::TLM_OK_RESPONSE;
}

bool k3x_stub_host::write_buf(uint64_t addr, const void* src, size_t len) {
    return data.write(addr, src, len) == tlm::TLM_OK_RESPONSE;
}

bool k3x_stub_host::get_dmi(uint64_t addr, tlm::tlm_dmi& dmi) {
    tlm::tlm_generic_payload tx;
    tx.set_command(tlm::TLM_READ_COMMAND);
    tx.set_address(addr);
    return data->get_direct_mem_ptr(tx, dmi);
}

bool k3x_stub_host::irq_level(size_t idx) const {
    if (idx >= m_irq_levels.size()) {
        return false;
    }
    return m_irq_levels[idx];
}

uint32_t k3x_stub_host::reset_count() const {
    return m_reset_count;
}

void k3x_stub_host::gpio_notify(const vcml::gpio_target_socket& socket) {
    size_t idx = irq.index_of(socket);
    if (idx >= m_irq_levels.size()) {
        m_irq_levels.resize(idx + 1, false);
    }
    m_irq_levels[idx] = socket.read();
}

std::unique_ptr<k3x_cpu_host> create_ap_cpu_host(const sc_core::sc_module_name& nm) {
    return std::make_unique<k3x_stub_host>(nm, 6);
}

std::unique_ptr<k3x_cpu_host> create_rt24_cpu_host(const sc_core::sc_module_name& nm) {
    return std::make_unique<k3x_stub_host>(nm, 1);
}

} // namespace k3x
