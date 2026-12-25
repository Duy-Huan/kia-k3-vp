#pragma once
// Standard Ref: ARM PrimeCell CLCD (PL111) / Linux DRM Simple-Framebuffer + vcml::ui::display

#include "k3x_registers.h"
#include <cstdint>
#include <vcml.h>

namespace k3x {

class k3x_dpu : public vcml::peripheral {
public:
    vcml::tlm_target_socket in;
    vcml::tlm_initiator_socket dma_out;
    vcml::gpio_initiator_socket irq;

    explicit k3x_dpu(const sc_core::sc_module_name& nm);
    ~k3x_dpu() override = default;

    void reset() override;
    uint32_t last_checksum() const;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_ctrl;
    uint32_t m_width;
    uint32_t m_height;
    uint32_t m_stride;
    uint32_t m_fb_lo;
    uint32_t m_fb_hi;
    uint32_t m_irq_stat;
    uint32_t m_frame_cnt;
    uint32_t m_last_checksum;

    void scanout_frame();
    void update_irq();
};

} // namespace k3x
