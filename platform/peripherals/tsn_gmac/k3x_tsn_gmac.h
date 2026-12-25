#pragma once
// Standard Ref: Synopsys DWC_ether_qos (GMAC) + IEEE 1588 PTP Hardware Clock (PHC)

#include "k3x_registers.h"
#include <cstdint>
#include <deque>
#include <vcml.h>

namespace k3x {

class k3x_tsn_gmac : public vcml::peripheral {
public:
    vcml::tlm_target_socket in;
    vcml::gpio_initiator_socket irq;

    explicit k3x_tsn_gmac(const sc_core::sc_module_name& nm);
    ~k3x_tsn_gmac() override = default;
    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_mac_config;
    uint32_t m_irq_stat;
    uint32_t m_irq_en;
    uint32_t m_tx_cnt;
    uint32_t m_ptp_ctrl;
    uint32_t m_tas_ctrl;
    std::deque<uint32_t> m_rx_fifo;

    void update_irq();
};

} // namespace k3x
