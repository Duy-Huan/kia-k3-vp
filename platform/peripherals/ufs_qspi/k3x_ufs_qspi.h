#pragma once
// Standard Ref: JEDEC JESD223D UFSHCI v2.1/2.2 + Chipyard/SiFive QSPI Flash Controller

#include "k3x_registers.h"
#include <cstdint>
#include <deque>
#include <vcml.h>

namespace k3x {

class k3x_ufs_ctrl : public vcml::peripheral {
public:
    vcml::tlm_target_socket in;
    vcml::gpio_initiator_socket irq;

    explicit k3x_ufs_ctrl(const sc_core::sc_module_name& nm);
    ~k3x_ufs_ctrl() override = default;
    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_is;
    uint32_t m_ie;
    uint32_t m_hce;
    uint32_t m_utrlba;
    uint32_t m_utrldbr;
    uint32_t m_uiccmd;

    void update_irq();
};

class k3x_qspi : public vcml::peripheral {
public:
    vcml::tlm_target_socket in;
    vcml::gpio_initiator_socket irq;

    explicit k3x_qspi(const sc_core::sc_module_name& nm);
    ~k3x_qspi() override = default;
    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_sckdiv;
    uint32_t m_csmode;
    uint32_t m_fctrl;
    std::deque<uint8_t> m_rx_fifo;
};

} // namespace k3x
