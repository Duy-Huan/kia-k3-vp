#pragma once
// Standard Ref: OpenTitan pwrmgr/clkmgr/rstmgr + ARM PrimeCell SP805 Watchdog

#include "k3x_registers.h"
#include <vcml.h>

namespace k3x {

class k3x_pmu : public vcml::peripheral {
public:
    static constexpr uint32_t WDOG_UNLOCK_KEY = 0x1ACCE551U;

    vcml::tlm_target_socket in;
    vcml::clk_initiator_socket pll_clk_out;
    vcml::gpio_initiator_socket sw_rst_out;
    vcml::gpio_initiator_socket irq_pmu;
    vcml::gpio_initiator_socket irq_tsens;
    vcml::gpio_initiator_socket irq_wdog;

    explicit k3x_pmu(const sc_core::sc_module_name& nm);
    ~k3x_pmu() override = default;

    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_pwr_ctrl;
    uint32_t m_pll_cfg;
    uint32_t m_rst_cause;
    uint32_t m_tsens_ctrl;
    uint32_t m_tsens_data;
    uint32_t m_tsens_thresh;
    uint32_t m_pmu_irq_stat;

    uint32_t m_wdog_load;
    uint32_t m_wdog_ctrl;
    uint32_t m_wdog_ris;
    bool m_wdog_locked;
    sc_core::sc_event m_wdog_ev;

    void on_wdog_timeout();
    void check_thermal();
    void update_irqs();
};

} // namespace k3x
