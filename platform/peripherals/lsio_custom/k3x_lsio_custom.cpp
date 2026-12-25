#include "k3x_lsio_custom.h"
#include <algorithm>
#include <cstring>

namespace k3x {

using namespace k3x::regs::lsio_custom;

// PWM
k3x_pwm::k3x_pwm(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), irq("irq"), m_cfg(0), m_enable(0) {
    m_duty.fill(0);
}
void k3x_pwm::reset() {
    vcml::peripheral::reset();
    m_cfg = 0;
    m_enable = 0;
    m_duty.fill(0);
}
tlm::tlm_response_status k3x_pwm::read(const vcml::range& addr, void* data, const vcml::tlm_sbi&) {
    uint32_t val = 0;
    if (addr.start == PWM_CFG_OFFSET)
        val = m_cfg;
    else if (addr.start == PWM_ENABLE_OFFSET)
        val = m_enable;
    else if (addr.start >= PWM_DUTY_0_OFFSET && addr.start < PWM_DUTY_0_OFFSET + NUM_CH * 4U) {
        val = m_duty[(addr.start - PWM_DUTY_0_OFFSET) / 4U];
    }
    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}
tlm::tlm_response_status k3x_pwm::write(const vcml::range& addr, const void* data,
                                        const vcml::tlm_sbi&) {
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));
    if (addr.start == PWM_CFG_OFFSET)
        m_cfg = val;
    else if (addr.start == PWM_ENABLE_OFFSET)
        m_enable = val;
    else if (addr.start >= PWM_DUTY_0_OFFSET && addr.start < PWM_DUTY_0_OFFSET + NUM_CH * 4U) {
        m_duty[(addr.start - PWM_DUTY_0_OFFSET) / 4U] = val;
    }
    return tlm::TLM_OK_RESPONSE;
}

// I2S
k3x_i2s::k3x_i2s(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), irq("irq"), m_ier(0), m_sample_cnt(0) {}
void k3x_i2s::reset() {
    vcml::peripheral::reset();
    m_ier = 0;
    m_sample_cnt = 0;
}
tlm::tlm_response_status k3x_i2s::read(const vcml::range& addr, void* data, const vcml::tlm_sbi&) {
    uint32_t val = 0;
    if (addr.start == I2S_IER_OFFSET)
        val = m_ier;
    else if (addr.start == I2S_STAT_OFFSET)
        val = ((m_sample_cnt & 0xFFFFU) << 16) | 1U;
    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}
tlm::tlm_response_status k3x_i2s::write(const vcml::range& addr, const void* data,
                                        const vcml::tlm_sbi&) {
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));
    if (addr.start == I2S_IER_OFFSET)
        m_ier = val & 1U;
    else if (addr.start == I2S_TXDATA_OFFSET && m_ier != 0)
        ++m_sample_cnt;
    return tlm::TLM_OK_RESPONSE;
}

// IR-RX
k3x_ir_rx::k3x_ir_rx(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), irq("irq"), m_ctrl(0), m_code(0) {}
void k3x_ir_rx::reset() {
    vcml::peripheral::reset();
    m_ctrl = 0;
    m_code = 0;
    if (irq.is_bound())
        irq.write(false);
}
tlm::tlm_response_status k3x_ir_rx::read(const vcml::range& addr, void* data,
                                         const vcml::tlm_sbi&) {
    uint32_t val = 0;
    if (addr.start == IR_CTRL_OFFSET)
        val = m_ctrl;
    else if (addr.start == IR_RX_CODE_OFFSET) {
        val = m_code;
        if (irq.is_bound())
            irq.write(false);
    }
    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}
tlm::tlm_response_status k3x_ir_rx::write(const vcml::range& addr, const void* data,
                                          const vcml::tlm_sbi&) {
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));
    if (addr.start == IR_CTRL_OFFSET)
        m_ctrl = val;
    else if (addr.start == IR_RX_CODE_OFFSET && (m_ctrl & 1U) != 0) {
        m_code = val;
        if ((m_ctrl & 2U) != 0 && irq.is_bound())
            irq.write(true);
    }
    return tlm::TLM_OK_RESPONSE;
}

// eSPI
k3x_espi::k3x_espi(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), irq("irq"), m_ctrl(ESPI_CTRL_RESET), m_vw_data(0) {}
void k3x_espi::reset() {
    vcml::peripheral::reset();
    m_ctrl = ESPI_CTRL_RESET;
    m_vw_data = 0;
    if (irq.is_bound())
        irq.write(false);
}
tlm::tlm_response_status k3x_espi::read(const vcml::range& addr, void* data, const vcml::tlm_sbi&) {
    uint32_t val = 0;
    if (addr.start == ESPI_CTRL_OFFSET)
        val = m_ctrl;
    else if (addr.start == ESPI_VW_DATA_OFFSET) {
        val = m_vw_data;
        if (irq.is_bound())
            irq.write(false);
    }
    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}
tlm::tlm_response_status k3x_espi::write(const vcml::range& addr, const void* data,
                                         const vcml::tlm_sbi&) {
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));
    if (addr.start == ESPI_CTRL_OFFSET)
        m_ctrl = val;
    else if (addr.start == ESPI_VW_DATA_OFFSET && (m_ctrl & 1U) != 0) {
        m_vw_data = val;
        if (irq.is_bound())
            irq.write(true);
    }
    return tlm::TLM_OK_RESPONSE;
}

// CAN-FD
k3x_canfd::k3x_canfd(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), irq("irq"), m_ctrl(CAN_CTRL_RESET), m_tx_id(0), m_rx_id(0),
      m_rx_data(0) {}
void k3x_canfd::reset() {
    vcml::peripheral::reset();
    m_ctrl = CAN_CTRL_RESET;
    m_tx_id = 0;
    m_rx_id = 0;
    m_rx_data = 0;
    if (irq.is_bound())
        irq.write(false);
}
tlm::tlm_response_status k3x_canfd::read(const vcml::range& addr, void* data,
                                         const vcml::tlm_sbi&) {
    uint32_t val = 0;
    if (addr.start == CAN_CTRL_OFFSET)
        val = m_ctrl;
    else if (addr.start == CAN_TX_ID_OFFSET)
        val = m_tx_id;
    else if (addr.start == CAN_RX_ID_OFFSET)
        val = m_rx_id;
    else if (addr.start == CAN_RX_DATA_OFFSET) {
        val = m_rx_data;
        if (irq.is_bound())
            irq.write(false);
    }
    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}
tlm::tlm_response_status k3x_canfd::write(const vcml::range& addr, const void* data,
                                          const vcml::tlm_sbi&) {
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));
    if (addr.start == CAN_CTRL_OFFSET)
        m_ctrl = val;
    else if (addr.start == CAN_TX_ID_OFFSET)
        m_tx_id = val;
    else if (addr.start == CAN_TX_DATA_OFFSET && (m_ctrl & 0x80U) != 0) {
        m_rx_id = m_tx_id;
        m_rx_data = val;
        if (irq.is_bound())
            irq.write(true);
    }
    return tlm::TLM_OK_RESPONSE;
}

// USB xHCI/EHCI
k3x_usb_ctrl::k3x_usb_ctrl(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), irq("irq"), m_usbcmd(0), m_usbsts(USB_USBSTS_RESET) {}
void k3x_usb_ctrl::reset() {
    vcml::peripheral::reset();
    m_usbcmd = 0;
    m_usbsts = USB_USBSTS_RESET;
}
tlm::tlm_response_status k3x_usb_ctrl::read(const vcml::range& addr, void* data,
                                            const vcml::tlm_sbi&) {
    uint32_t val = 0;
    if (addr.start == USB_CAPLENGTH_OFFSET)
        val = USB_CAPLENGTH_RESET;
    else if (addr.start == USB_USBCMD_OFFSET)
        val = m_usbcmd;
    else if (addr.start == USB_USBSTS_OFFSET)
        val = m_usbsts;
    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}
tlm::tlm_response_status k3x_usb_ctrl::write(const vcml::range& addr, const void* data,
                                             const vcml::tlm_sbi&) {
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));
    if (addr.start == USB_USBCMD_OFFSET) {
        if ((val & 0x2U) != 0) {
            m_usbcmd = 0;
            m_usbsts = 0x1U;
        } else {
            m_usbcmd = val & 0x1U;
            m_usbsts = (m_usbcmd & 0x1U) ? (m_usbsts & ~0x1U) : (m_usbsts | 0x1U);
        }
    } else if (addr.start == USB_USBSTS_OFFSET) {
        m_usbsts &= ~(val & ~0x1U);
    }
    return tlm::TLM_OK_RESPONSE;
}

} // namespace k3x
