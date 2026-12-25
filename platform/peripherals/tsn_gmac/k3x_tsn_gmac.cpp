#include "k3x_tsn_gmac.h"
#include <algorithm>
#include <cstring>

namespace k3x {

using namespace k3x::regs::tsn_gmac;

k3x_tsn_gmac::k3x_tsn_gmac(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), irq("irq"), m_mac_config(0), m_irq_stat(0), m_irq_en(0),
      m_tx_cnt(0), m_ptp_ctrl(PTP_CTRL_RESET), m_tas_ctrl(0) {}

void k3x_tsn_gmac::reset() {
    vcml::peripheral::reset();
    m_mac_config = 0;
    m_irq_stat = 0;
    m_irq_en = 0;
    m_tx_cnt = 0;
    m_ptp_ctrl = PTP_CTRL_RESET;
    m_tas_ctrl = 0;
    m_rx_fifo.clear();
    update_irq();
}

void k3x_tsn_gmac::update_irq() {
    if (irq.is_bound()) {
        irq.write((m_irq_stat & m_irq_en) != 0);
    }
}

tlm::tlm_response_status k3x_tsn_gmac::read(const vcml::range& addr, void* data,
                                            const vcml::tlm_sbi& info) {
    uint64_t off = addr.start;
    uint32_t val = 0;
    if (off == MAC_CONFIG_OFFSET)
        val = m_mac_config;
    else if (off == MAC_VERSION_OFFSET)
        val = MAC_VERSION_RESET;
    else if (off == IRQ_STAT_OFFSET)
        val = m_irq_stat;
    else if (off == IRQ_EN_OFFSET)
        val = m_irq_en;
    else if (off == RX_DATA_OFFSET) {
        if (!m_rx_fifo.empty()) {
            val = m_rx_fifo.front();
            m_rx_fifo.pop_front();
        }
    } else if (off == FIFO_STAT_OFFSET) {
        val = ((m_tx_cnt & 0xFFFFU) << 16) | static_cast<uint32_t>(m_rx_fifo.size() & 0xFFFFU);
    } else if (off == PTP_CTRL_OFFSET) {
        val = m_ptp_ctrl;
    } else if (off == PTP_SEC_OFFSET && (m_ptp_ctrl & 1U) != 0) {
        uint64_t ns = static_cast<uint64_t>(sc_core::sc_time_stamp().to_seconds() * 1e9);
        val = static_cast<uint32_t>(ns / 1000000000ULL);
    } else if (off == PTP_NSEC_OFFSET && (m_ptp_ctrl & 1U) != 0) {
        uint64_t ns = static_cast<uint64_t>(sc_core::sc_time_stamp().to_seconds() * 1e9);
        val = static_cast<uint32_t>(ns % 1000000000ULL);
    } else if (off == TSN_TAS_CTRL_OFFSET) {
        val = m_tas_ctrl;
    }
    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}

tlm::tlm_response_status k3x_tsn_gmac::write(const vcml::range& addr, const void* data,
                                             const vcml::tlm_sbi& info) {
    uint64_t off = addr.start;
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));
    if (off == MAC_CONFIG_OFFSET)
        m_mac_config = val;
    else if (off == IRQ_STAT_OFFSET)
        m_irq_stat &= ~val;
    else if (off == IRQ_EN_OFFSET)
        m_irq_en = val;
    else if (off == TX_DATA_OFFSET && (m_mac_config & 0x2U) != 0) {
        ++m_tx_cnt;
        m_irq_stat |= 0x1U; // TX_DONE
        if ((m_mac_config & 0x1001U) == 0x1001U) {
            m_rx_fifo.push_back(val);
            m_irq_stat |= 0x2U; // RX_READY
        }
    } else if (off == PTP_CTRL_OFFSET)
        m_ptp_ctrl = val;
    else if (off == TSN_TAS_CTRL_OFFSET)
        m_tas_ctrl = val;
    update_irq();
    return tlm::TLM_OK_RESPONSE;
}

} // namespace k3x
