#pragma once
// Standard Ref: OpenTitan pwm + Synopsys dw_i2s + NEC IR-RX + Intel eSPI + Bosch M_CAN + xHCI

#include "k3x_registers.h"
#include <array>
#include <cstdint>
#include <vcml.h>

namespace k3x {

class k3x_pwm : public vcml::peripheral {
public:
    static constexpr size_t NUM_CH = 20;
    vcml::tlm_target_socket in;
    vcml::gpio_initiator_socket irq;

    explicit k3x_pwm(const sc_core::sc_module_name& nm);
    ~k3x_pwm() override = default;
    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_cfg;
    uint32_t m_enable;
    std::array<uint32_t, NUM_CH> m_duty;
};

class k3x_i2s : public vcml::peripheral {
public:
    vcml::tlm_target_socket in;
    vcml::gpio_initiator_socket irq;

    explicit k3x_i2s(const sc_core::sc_module_name& nm);
    ~k3x_i2s() override = default;
    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_ier;
    uint32_t m_sample_cnt;
};

class k3x_ir_rx : public vcml::peripheral {
public:
    vcml::tlm_target_socket in;
    vcml::gpio_initiator_socket irq;

    explicit k3x_ir_rx(const sc_core::sc_module_name& nm);
    ~k3x_ir_rx() override = default;
    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_ctrl;
    uint32_t m_code;
};

class k3x_espi : public vcml::peripheral {
public:
    vcml::tlm_target_socket in;
    vcml::gpio_initiator_socket irq;

    explicit k3x_espi(const sc_core::sc_module_name& nm);
    ~k3x_espi() override = default;
    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_ctrl;
    uint32_t m_vw_data;
};

class k3x_canfd : public vcml::peripheral {
public:
    vcml::tlm_target_socket in;
    vcml::gpio_initiator_socket irq;

    explicit k3x_canfd(const sc_core::sc_module_name& nm);
    ~k3x_canfd() override = default;
    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_ctrl;
    uint32_t m_tx_id;
    uint32_t m_rx_id;
    uint32_t m_rx_data;
};

class k3x_usb_ctrl : public vcml::peripheral {
public:
    vcml::tlm_target_socket in;
    vcml::gpio_initiator_socket irq;

    explicit k3x_usb_ctrl(const sc_core::sc_module_name& nm);
    ~k3x_usb_ctrl() override = default;
    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_usbcmd;
    uint32_t m_usbsts;
};

} // namespace k3x
