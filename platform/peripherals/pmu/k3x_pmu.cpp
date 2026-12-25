#include "k3x_pmu.h"
#include <algorithm>
#include <cstring>

namespace k3x {

using namespace k3x::regs::pmu;

k3x_pmu::k3x_pmu(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), pll_clk_out("pll_clk_out"), sw_rst_out("sw_rst_out"),
      irq_pmu("irq_pmu"), irq_tsens("irq_tsens"), irq_wdog("irq_wdog"), m_pwr_ctrl(PWR_CTRL_RESET),
      m_pll_cfg(PLL_CFG_RESET), m_rst_cause(RST_CAUSE_RESET), m_tsens_ctrl(TSENS_CTRL_RESET),
      m_tsens_data(TSENS_DATA_RESET), m_tsens_thresh(TSENS_THRESH_RESET), m_pmu_irq_stat(0),
      m_wdog_load(WDOG_LOAD_RESET), m_wdog_ctrl(0), m_wdog_ris(0), m_wdog_locked(false) {
    SC_HAS_PROCESS(k3x_pmu);
    SC_METHOD(on_wdog_timeout);
    sensitive << m_wdog_ev;
    dont_initialize();
}

void k3x_pmu::reset() {
    vcml::peripheral::reset();
    m_pwr_ctrl = PWR_CTRL_RESET;
    m_pll_cfg = PLL_CFG_RESET;
    m_rst_cause = RST_CAUSE_RESET;
    m_tsens_ctrl = TSENS_CTRL_RESET;
    m_tsens_data = TSENS_DATA_RESET;
    m_tsens_thresh = TSENS_THRESH_RESET;
    m_pmu_irq_stat = 0;
    m_wdog_load = WDOG_LOAD_RESET;
    m_wdog_ctrl = 0;
    m_wdog_ris = 0;
    m_wdog_locked = false;
    m_wdog_ev.cancel();
    if (pll_clk_out.is_bound()) {
        pll_clk_out.set_hz(static_cast<vcml::hz_t>(m_pll_cfg) * 24ULL * vcml::MHz);
    }
    update_irqs();
}

void k3x_pmu::on_wdog_timeout() {
    if ((m_wdog_ctrl & 0x1U) != 0) {
        m_wdog_ris = 1U;
        update_irqs();
    }
}

void k3x_pmu::check_thermal() {
    if ((m_tsens_ctrl & 0x1U) != 0 && m_tsens_data >= m_tsens_thresh) {
        m_pmu_irq_stat |= 0x1U;
    }
    update_irqs();
}

void k3x_pmu::update_irqs() {
    if (irq_pmu.is_bound()) {
        irq_pmu.write((m_pmu_irq_stat & 0x2U) != 0);
    }
    if (irq_tsens.is_bound()) {
        irq_tsens.write((m_pmu_irq_stat & 0x1U) != 0);
    }
    if (irq_wdog.is_bound()) {
        irq_wdog.write((m_wdog_ris & 0x1U) != 0);
    }
}

tlm::tlm_response_status k3x_pmu::read(const vcml::range& addr, void* data,
                                       const vcml::tlm_sbi& info) {
    uint64_t off = addr.start;
    uint32_t val = 0;

    if (off == PWR_CTRL_OFFSET || off == PWR_STAT_OFFSET)
        val = m_pwr_ctrl;
    else if (off == PLL_CFG_OFFSET)
        val = m_pll_cfg;
    else if (off == PLL_STAT_OFFSET)
        val = PLL_STAT_RESET;
    else if (off == RST_CAUSE_OFFSET)
        val = m_rst_cause;
    else if (off == TSENS_CTRL_OFFSET)
        val = m_tsens_ctrl;
    else if (off == TSENS_DATA_OFFSET)
        val = m_tsens_data;
    else if (off == TSENS_THRESH_OFFSET)
        val = m_tsens_thresh;
    else if (off == PMU_IRQ_STAT_OFFSET)
        val = m_pmu_irq_stat;
    else if (off == WDOG_LOAD_OFFSET || off == WDOG_VALUE_OFFSET)
        val = m_wdog_load;
    else if (off == WDOG_CTRL_OFFSET)
        val = m_wdog_ctrl;
    else if (off == WDOG_RIS_OFFSET)
        val = m_wdog_ris;
    else if (off == WDOG_LOCK_OFFSET)
        val = m_wdog_locked ? 1U : 0U;

    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}

tlm::tlm_response_status k3x_pmu::write(const vcml::range& addr, const void* data,
                                        const vcml::tlm_sbi& info) {
    uint64_t off = addr.start;
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));

    if (off == PWR_CTRL_OFFSET) {
        m_pwr_ctrl = val & 0x3FU;
        m_pmu_irq_stat |= 0x2U;
        update_irqs();
    } else if (off == PLL_CFG_OFFSET) {
        m_pll_cfg = std::max<uint32_t>(1U, val & 0xFFU);
        if (pll_clk_out.is_bound()) {
            pll_clk_out.set_hz(static_cast<vcml::hz_t>(m_pll_cfg) * 24ULL * vcml::MHz);
        }
    } else if (off == RST_CTRL_OFFSET && val != 0) {
        m_rst_cause |= 0x2U;
        if (sw_rst_out.is_bound()) {
            sw_rst_out.pulse();
        }
    } else if (off == RST_CAUSE_OFFSET) {
        m_rst_cause &= ~val;
    } else if (off == TSENS_CTRL_OFFSET) {
        m_tsens_ctrl = val;
        check_thermal();
    } else if (off == TSENS_DATA_OFFSET) {
        m_tsens_data = val;
        check_thermal();
    } else if (off == TSENS_THRESH_OFFSET) {
        m_tsens_thresh = val;
        check_thermal();
    } else if (off == PMU_IRQ_STAT_OFFSET) {
        m_pmu_irq_stat &= ~val;
        update_irqs();
    } else if (off == WDOG_LOCK_OFFSET) {
        m_wdog_locked = (val != WDOG_UNLOCK_KEY);
    } else if (!m_wdog_locked) {
        if (off == WDOG_LOAD_OFFSET) {
            m_wdog_load = val;
        } else if (off == WDOG_CTRL_OFFSET) {
            m_wdog_ctrl = val & 0x3U;
            m_wdog_ev.cancel();
            if ((m_wdog_ctrl & 0x1U) != 0) {
                sc_core::sc_time dt = clock_cycles(m_wdog_load);
                m_wdog_ev.notify(dt);
            }
        } else if (off == WDOG_INTCLR_OFFSET) {
            m_wdog_ris = 0;
            update_irqs();
        }
    }

    return tlm::TLM_OK_RESPONSE;
}

} // namespace k3x
