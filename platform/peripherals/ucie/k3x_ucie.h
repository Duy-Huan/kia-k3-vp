#pragma once
// Standard Ref: Universal Chiplet Interconnect Express (UCIe) Specification v1.1

#include "k3x_registers.h"
#include <array>
#include <cstdint>
#include <vcml.h>

namespace k3x {

class k3x_ucie_bridge : public vcml::peripheral {
public:
    vcml::tlm_target_socket in;
    vcml::tlm_target_socket aperture_in;
    vcml::tlm_initiator_socket peer_out;
    vcml::gpio_initiator_socket irq;

    explicit k3x_ucie_bridge(const sc_core::sc_module_name& nm);
    ~k3x_ucie_bridge() override = default;
    void reset() override;

protected:
    unsigned int transport(tlm::tlm_generic_payload& tx, const vcml::tlm_sbi& info,
                           vcml::address_space as) override;
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_link_ctrl;
    uint32_t m_remote_base;
    uint32_t m_tx_count;
    uint32_t m_irq_stat;
    std::array<uint8_t, 4096> m_loopback_buf;

    void update_irq();
};

} // namespace k3x
