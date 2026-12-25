#pragma once
// Standard Ref: RISC-V Advanced Interrupt Architecture (AIA) Specification v1.0
// Chapters 3 (IMSIC) & 4 (APLIC).

#include "k3x_registers.h"
#include <array>
#include <cstdint>
#include <vcml.h>

namespace k3x {

class k3x_aplic : public vcml::peripheral {
public:
    static constexpr size_t MAX_IRQS = 64;
    static constexpr size_t MAX_HARTS = 6;

    vcml::tlm_target_socket in;
    vcml::tlm_initiator_socket msi_out;
    vcml::gpio_target_array<> irq_in;
    vcml::gpio_initiator_array<> irq_out;

    k3x_aplic(const sc_core::sc_module_name& nm, size_t num_harts = MAX_HARTS);
    ~k3x_aplic() override = default;

    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;
    void gpio_notify(const vcml::gpio_target_socket& socket) override;

private:
    size_t m_num_harts;
    uint32_t m_domaincfg;
    std::array<uint32_t, MAX_IRQS> m_sourcecfg;
    std::array<uint32_t, MAX_IRQS> m_target;
    uint64_t m_pending;
    uint64_t m_enabled;
    uint64_t m_input_raw;
    std::array<uint32_t, MAX_HARTS> m_idelivery;
    std::array<uint32_t, MAX_HARTS> m_ithreshold;

    uint32_t top_interrupt(size_t hart) const;
    void send_msi(uint32_t hart, uint32_t eiid);
    void update_outputs();
};

class k3x_imsic : public vcml::peripheral {
public:
    static constexpr size_t MAX_HARTS = 6;

    vcml::tlm_target_socket in;
    vcml::tlm_target_socket in_msi;
    vcml::gpio_initiator_array<> irq_out;

    k3x_imsic(const sc_core::sc_module_name& nm, size_t num_harts = MAX_HARTS);
    ~k3x_imsic() override = default;

    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    size_t m_num_harts;
    std::array<uint32_t, MAX_HARTS> m_eip0;
    std::array<uint32_t, MAX_HARTS> m_eie0;

    uint32_t top_eiid(size_t hart) const;
    void update_hart_irq(size_t hart);
};

} // namespace k3x
