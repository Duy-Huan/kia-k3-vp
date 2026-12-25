#include "k3x_ufs_qspi.h"
#include <algorithm>
#include <cstring>

namespace k3x {

using namespace k3x::regs::ufs_qspi;

k3x_ufs_ctrl::k3x_ufs_ctrl(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), irq("irq"), m_is(0), m_ie(0), m_hce(0), m_utrlba(0),
      m_utrldbr(0), m_uiccmd(0) {}

void k3x_ufs_ctrl::reset() {
    vcml::peripheral::reset();
    m_is = 0;
    m_ie = 0;
    m_hce = 0;
    m_utrlba = 0;
    m_utrldbr = 0;
    m_uiccmd = 0;
    update_irq();
}

void k3x_ufs_ctrl::update_irq() {
    if (irq.is_bound()) {
        irq.write((m_is & m_ie) != 0);
    }
}

tlm::tlm_response_status k3x_ufs_ctrl::read(const vcml::range& addr, void* data,
                                            const vcml::tlm_sbi& info) {
    uint32_t val = 0;
    if (addr.start == UFS_CAP_OFFSET)
        val = UFS_CAP_RESET;
    else if (addr.start == UFS_VER_OFFSET)
        val = UFS_VER_RESET;
    else if (addr.start == UFS_IS_OFFSET)
        val = m_is;
    else if (addr.start == UFS_IE_OFFSET)
        val = m_ie;
    else if (addr.start == UFS_HCS_OFFSET)
        val = UFS_HCS_RESET;
    else if (addr.start == UFS_HCE_OFFSET)
        val = m_hce;
    else if (addr.start == UFS_UTRLBA_OFFSET)
        val = m_utrlba;
    else if (addr.start == UFS_UTRLDBR_OFFSET)
        val = m_utrldbr;
    else if (addr.start == UFS_UICCMD_OFFSET)
        val = m_uiccmd;
    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}

tlm::tlm_response_status k3x_ufs_ctrl::write(const vcml::range& addr, const void* data,
                                             const vcml::tlm_sbi& info) {
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));
    if (addr.start == UFS_IS_OFFSET) {
        m_is &= ~val;
    } else if (addr.start == UFS_IE_OFFSET) {
        m_ie = val;
    } else if (addr.start == UFS_HCE_OFFSET) {
        m_hce = val & 0x1U;
    } else if (addr.start == UFS_UTRLBA_OFFSET) {
        m_utrlba = val;
    } else if (addr.start == UFS_UTRLDBR_OFFSET && val != 0 && m_hce != 0) {
        m_utrldbr = 0;
        m_is |= 0x1U; // UTRCS
    } else if (addr.start == UFS_UICCMD_OFFSET && m_hce != 0) {
        m_uiccmd = val;
        m_is |= 0x400U; // UCCS
    }
    update_irq();
    return tlm::TLM_OK_RESPONSE;
}

k3x_qspi::k3x_qspi(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), irq("irq"), m_sckdiv(QSPI_SCKDIV_RESET), m_csmode(0),
      m_fctrl(QSPI_FCTRL_RESET) {}

void k3x_qspi::reset() {
    vcml::peripheral::reset();
    m_sckdiv = QSPI_SCKDIV_RESET;
    m_csmode = 0;
    m_fctrl = QSPI_FCTRL_RESET;
    m_rx_fifo.clear();
}

tlm::tlm_response_status k3x_qspi::read(const vcml::range& addr, void* data,
                                        const vcml::tlm_sbi& info) {
    uint32_t val = 0;
    if (addr.start == QSPI_SCKDIV_OFFSET)
        val = m_sckdiv;
    else if (addr.start == QSPI_CSMODE_OFFSET)
        val = m_csmode;
    else if (addr.start == QSPI_FCTRL_OFFSET)
        val = m_fctrl;
    else if (addr.start == QSPI_RXDATA_OFFSET) {
        if (m_rx_fifo.empty()) {
            val = 0x80000000U;
        } else {
            val = m_rx_fifo.front();
            m_rx_fifo.pop_front();
        }
    }
    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}

tlm::tlm_response_status k3x_qspi::write(const vcml::range& addr, const void* data,
                                         const vcml::tlm_sbi& info) {
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));
    if (addr.start == QSPI_SCKDIV_OFFSET)
        m_sckdiv = val;
    else if (addr.start == QSPI_CSMODE_OFFSET)
        m_csmode = val;
    else if (addr.start == QSPI_FCTRL_OFFSET)
        m_fctrl = val & 0x1U;
    else if (addr.start == QSPI_TXDATA_OFFSET) {
        uint8_t cmd = static_cast<uint8_t>(val & 0xFFU);
        if (cmd == 0x9FU) {
            m_rx_fifo.push_back(0xEFU);
            m_rx_fifo.push_back(0x40U);
            m_rx_fifo.push_back(0x18U);
        } else {
            m_rx_fifo.push_back(0x00U);
        }
    }
    return tlm::TLM_OK_RESPONSE;
}

} // namespace k3x
