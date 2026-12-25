#include "k3x_ucie.h"
#include <algorithm>
#include <cstring>

namespace k3x {

using namespace k3x::regs::ucie;

k3x_ucie_bridge::k3x_ucie_bridge(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in", vcml::VCML_AS_DEFAULT),
      aperture_in("aperture_in", vcml::VCML_AS_DEFAULT + 1), peer_out("peer_out"), irq("irq"),
      m_link_ctrl(LINK_CTRL_RESET), m_remote_base(0), m_tx_count(0), m_irq_stat(0) {
    m_loopback_buf.fill(0);
}

void k3x_ucie_bridge::reset() {
    vcml::peripheral::reset();
    m_link_ctrl = LINK_CTRL_RESET;
    m_remote_base = 0;
    m_tx_count = 0;
    m_irq_stat = 0;
    m_loopback_buf.fill(0);
    update_irq();
}

void k3x_ucie_bridge::update_irq() {
    if (irq.is_bound()) {
        irq.write((m_irq_stat & 0x1U) != 0);
    }
}

unsigned int k3x_ucie_bridge::transport(tlm::tlm_generic_payload& tx, const vcml::tlm_sbi& info,
                                        vcml::address_space as) {
    if (as == vcml::VCML_AS_DEFAULT) {
        return vcml::peripheral::transport(tx, info, as);
    }
    if ((m_link_ctrl & 0x1U) == 0) {
        tx.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
        return 0;
    }
    ++m_tx_count;
    if ((m_link_ctrl & 0x2U) != 0 || !peer_out.is_bound()) {
        size_t off = tx.get_address() % m_loopback_buf.size();
        size_t len = std::min<size_t>(tx.get_data_length(), m_loopback_buf.size() - off);
        if (tx.is_write()) {
            std::memcpy(&m_loopback_buf[off], tx.get_data_ptr(), len);
        } else {
            std::memcpy(tx.get_data_ptr(), &m_loopback_buf[off], len);
        }
        tx.set_response_status(tlm::TLM_OK_RESPONSE);
        return static_cast<unsigned int>(len);
    }
    uint64_t orig = tx.get_address();
    tx.set_address(orig + m_remote_base);
    unsigned int n = peer_out.send(tx, info);
    tx.set_address(orig);
    return n;
}

tlm::tlm_response_status k3x_ucie_bridge::read(const vcml::range& addr, void* data,
                                               const vcml::tlm_sbi& info) {
    uint32_t val = 0;
    if (addr.start == LINK_CTRL_OFFSET)
        val = m_link_ctrl;
    else if (addr.start == LINK_STAT_OFFSET)
        val = (m_link_ctrl & 1U) ? LINK_STAT_RESET : 0U;
    else if (addr.start == REMOTE_BASE_OFFSET)
        val = m_remote_base;
    else if (addr.start == TX_COUNT_OFFSET)
        val = m_tx_count;
    else if (addr.start == IRQ_STAT_OFFSET)
        val = m_irq_stat;
    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}

tlm::tlm_response_status k3x_ucie_bridge::write(const vcml::range& addr, const void* data,
                                                const vcml::tlm_sbi& info) {
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));
    if (addr.start == LINK_CTRL_OFFSET)
        m_link_ctrl = val & 0x3U;
    else if (addr.start == REMOTE_BASE_OFFSET)
        m_remote_base = val;
    else if (addr.start == DOORBELL_OFFSET && val != 0) {
        m_irq_stat |= 0x1U;
        update_irq();
    } else if (addr.start == IRQ_STAT_OFFSET) {
        m_irq_stat &= ~val;
        update_irq();
    }
    return tlm::TLM_OK_RESPONSE;
}

} // namespace k3x
