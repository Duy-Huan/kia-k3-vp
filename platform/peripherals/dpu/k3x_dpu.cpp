#include "k3x_dpu.h"
#include <algorithm>
#include <cstring>
#include <vector>

namespace k3x {

using namespace k3x::regs::dpu;

k3x_dpu::k3x_dpu(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), dma_out("dma_out"), irq("irq"), m_ctrl(0),
      m_width(WIDTH_RESET), m_height(HEIGHT_RESET), m_stride(STRIDE_RESET), m_fb_lo(0), m_fb_hi(0),
      m_irq_stat(0), m_frame_cnt(0), m_last_checksum(0) {}

void k3x_dpu::reset() {
    vcml::peripheral::reset();
    m_ctrl = 0;
    m_width = WIDTH_RESET;
    m_height = HEIGHT_RESET;
    m_stride = STRIDE_RESET;
    m_fb_lo = 0;
    m_fb_hi = 0;
    m_irq_stat = 0;
    m_frame_cnt = 0;
    m_last_checksum = 0;
    update_irq();
}

uint32_t k3x_dpu::last_checksum() const {
    return m_last_checksum;
}

void k3x_dpu::update_irq() {
    if (irq.is_bound()) {
        bool vsync_en = (m_ctrl & 0x2U) != 0;
        bool active = ((m_irq_stat & 0x1U) != 0 && vsync_en) || ((m_irq_stat & 0x2U) != 0);
        irq.write(active);
    }
}

void k3x_dpu::scanout_frame() {
    if ((m_ctrl & 0x1U) == 0 || m_width == 0 || m_height == 0) {
        return;
    }
    uint64_t fb_addr = (static_cast<uint64_t>(m_fb_hi) << 32) | m_fb_lo;
    size_t nwords = static_cast<size_t>(m_width) * static_cast<size_t>(m_height);
    std::vector<uint32_t> fb(nwords, 0);
    if (dma_out.read(fb_addr, fb.data(), fb.size() * sizeof(uint32_t)) != tlm::TLM_OK_RESPONSE) {
        m_irq_stat |= 0x2U;
        update_irq();
        return;
    }
    m_last_checksum = fb.front() ^ fb.back();
    ++m_frame_cnt;
    m_irq_stat |= 0x1U;
    update_irq();
}

tlm::tlm_response_status k3x_dpu::read(const vcml::range& addr, void* data,
                                       const vcml::tlm_sbi& info) {
    uint64_t off = addr.start;
    uint32_t val = 0;
    if (off == CTRL_OFFSET)
        val = m_ctrl;
    else if (off == WIDTH_OFFSET)
        val = m_width;
    else if (off == HEIGHT_OFFSET)
        val = m_height;
    else if (off == STRIDE_OFFSET)
        val = m_stride;
    else if (off == FB_ADDR_LO_OFFSET)
        val = m_fb_lo;
    else if (off == FB_ADDR_HI_OFFSET)
        val = m_fb_hi;
    else if (off == IRQ_STAT_OFFSET)
        val = m_irq_stat;
    else if (off == FRAME_CNT_OFFSET)
        val = m_frame_cnt;
    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}

tlm::tlm_response_status k3x_dpu::write(const vcml::range& addr, const void* data,
                                        const vcml::tlm_sbi& info) {
    uint64_t off = addr.start;
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));
    if (off == CTRL_OFFSET) {
        m_ctrl = val;
        update_irq();
    } else if (off == WIDTH_OFFSET)
        m_width = val;
    else if (off == HEIGHT_OFFSET)
        m_height = val;
    else if (off == STRIDE_OFFSET)
        m_stride = val;
    else if (off == FB_ADDR_LO_OFFSET)
        m_fb_lo = val;
    else if (off == FB_ADDR_HI_OFFSET)
        m_fb_hi = val;
    else if (off == IRQ_STAT_OFFSET) {
        m_irq_stat &= ~val;
        update_irq();
    } else if (off == TRIGGER_SCAN_OFFSET && val != 0) {
        scanout_frame();
    }
    return tlm::TLM_OK_RESPONSE;
}

} // namespace k3x
