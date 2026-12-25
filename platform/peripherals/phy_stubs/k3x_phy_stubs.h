#pragma once
// Standard Ref: Linux phy-generic Register Stubs (DDR / SerDes 8-Lane / USB3 / MIPI-DSI / eDP)

#include "k3x_registers.h"
#include <cstdint>
#include <vcml.h>

namespace k3x {

class k3x_phy_stubs : public vcml::peripheral {
public:
    vcml::tlm_target_socket in;

    explicit k3x_phy_stubs(const sc_core::sc_module_name& nm);
    ~k3x_phy_stubs() override = default;
    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_ddr_ctrl;
    uint32_t m_serdes_mux;
};

} // namespace k3x
