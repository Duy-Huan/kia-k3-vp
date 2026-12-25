#include "k3x_phy_stubs.h"
#include <algorithm>
#include <cstring>

namespace k3x {

using namespace k3x::regs::phy_and_mm_stubs;

k3x_phy_stubs::k3x_phy_stubs(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), m_ddr_ctrl(0), m_serdes_mux(SERDES_MUX_CFG_RESET) {}

void k3x_phy_stubs::reset() {
    vcml::peripheral::reset();
    m_ddr_ctrl = 0;
    m_serdes_mux = SERDES_MUX_CFG_RESET;
}

tlm::tlm_response_status k3x_phy_stubs::read(const vcml::range& addr, void* data,
                                             const vcml::tlm_sbi& info) {
    uint32_t val = 0;
    if (addr.start == DDR_PHY_CTRL_OFFSET)
        val = m_ddr_ctrl;
    else if (addr.start == DDR_PHY_STAT_OFFSET)
        val = DDR_PHY_STAT_RESET;
    else if (addr.start == SERDES_MUX_CFG_OFFSET)
        val = m_serdes_mux;
    else if (addr.start == SERDES_PHY_STAT_OFFSET)
        val = 0x100U | (m_serdes_mux & 0xFFU);
    else if (addr.start == USB3_PHY_STAT_OFFSET)
        val = USB3_PHY_STAT_RESET;
    else if (addr.start == DISP_PHY_STAT_OFFSET)
        val = DISP_PHY_STAT_RESET;
    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}

tlm::tlm_response_status k3x_phy_stubs::write(const vcml::range& addr, const void* data,
                                              const vcml::tlm_sbi& info) {
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));
    if (addr.start == DDR_PHY_CTRL_OFFSET)
        m_ddr_ctrl = val;
    else if (addr.start == SERDES_MUX_CFG_OFFSET)
        m_serdes_mux = val & 0xFFU;
    return tlm::TLM_OK_RESPONSE;
}

} // namespace k3x
