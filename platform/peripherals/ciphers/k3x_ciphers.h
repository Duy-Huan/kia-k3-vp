#pragma once
// Standard Ref: OpenTitan aes/hmac/csrng/otp_ctrl backed by OpenSSL 3.x EVP

#include "k3x_registers.h"
#include <array>
#include <cstdint>
#include <vcml.h>

namespace k3x {

class k3x_ciphers : public vcml::peripheral {
public:
    vcml::tlm_target_socket in;
    vcml::tlm_initiator_socket dma_out;
    vcml::gpio_initiator_socket irq;

    explicit k3x_ciphers(const sc_core::sc_module_name& nm);
    ~k3x_ciphers() override = default;

    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_ctrl;
    uint32_t m_stat;
    uint32_t m_irq_stat;
    uint32_t m_src_lo;
    uint32_t m_src_hi;
    uint32_t m_dst_lo;
    uint32_t m_dst_hi;
    uint32_t m_data_len;
    std::array<uint32_t, 4> m_key;
    std::array<uint32_t, 4> m_iv;
    std::array<uint32_t, 8> m_digest;
    std::array<uint32_t, 8> m_efuse;

    void run_crypto();
    void update_irq();
};

} // namespace k3x
