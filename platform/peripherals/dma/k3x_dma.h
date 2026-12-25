#pragma once
// Standard Ref: ARM CoreLink DMA-330 (PL330) / Synopsys AXI-DMAC Channel Model

#include "k3x_registers.h"
#include <array>
#include <cstdint>
#include <vcml.h>

namespace k3x {

class k3x_dma : public vcml::peripheral {
public:
    static constexpr size_t NUM_CHANNELS = 4;

    vcml::tlm_target_socket in;
    vcml::tlm_initiator_socket dma_out;
    vcml::gpio_initiator_socket irq;

    explicit k3x_dma(const sc_core::sc_module_name& nm);
    ~k3x_dma() override = default;

    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    struct channel_t {
        uint32_t src_lo{0};
        uint32_t src_hi{0};
        uint32_t dst_lo{0};
        uint32_t dst_hi{0};
        uint32_t len{0};
        uint32_t ctrl{0};
        uint32_t stat{0};
        uint32_t xfer_cnt{0};
    };

    uint32_t m_global_ctrl;
    uint32_t m_irq_stat;
    uint32_t m_irq_mask;
    std::array<channel_t, NUM_CHANNELS> m_ch;

    void execute_channel(size_t idx);
    void update_irq();
};

} // namespace k3x
