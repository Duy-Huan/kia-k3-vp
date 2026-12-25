#include "k3x_dma.h"
#include <algorithm>
#include <cstring>
#include <vector>

namespace k3x {

using namespace k3x::regs::dma;

k3x_dma::k3x_dma(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), dma_out("dma_out"), irq("irq"),
      m_global_ctrl(GLOBAL_CTRL_RESET), m_irq_stat(0), m_irq_mask(IRQ_MASK_RESET) {}

void k3x_dma::reset() {
    vcml::peripheral::reset();
    m_global_ctrl = GLOBAL_CTRL_RESET;
    m_irq_stat = 0;
    m_irq_mask = IRQ_MASK_RESET;
    for (auto& c : m_ch) {
        c = channel_t{};
    }
    update_irq();
}

void k3x_dma::update_irq() {
    if (irq.is_bound()) {
        irq.write((m_irq_stat & m_irq_mask) != 0);
    }
}

void k3x_dma::execute_channel(size_t idx) {
    auto& c = m_ch[idx];
    if ((m_global_ctrl & 0x1U) == 0 || c.len == 0) {
        return;
    }

    uint64_t src = (static_cast<uint64_t>(c.src_hi) << 32) | c.src_lo;
    uint64_t dst = (static_cast<uint64_t>(c.dst_hi) << 32) | c.dst_lo;
    bool fill_mode = (c.ctrl & 0x4U) != 0;
    bool irq_en = (c.ctrl & 0x2U) != 0;

    std::vector<uint8_t> buf(c.len, 0);
    tlm::tlm_response_status st = tlm::TLM_OK_RESPONSE;

    if (fill_mode) {
        for (size_t i = 0; i < buf.size(); ++i) {
            buf[i] = static_cast<uint8_t>((c.src_lo >> ((i % 4) * 8)) & 0xFFU);
        }
    } else {
        st = dma_out.read(src, buf.data(), buf.size());
    }

    if (st == tlm::TLM_OK_RESPONSE) {
        st = dma_out.write(dst, buf.data(), buf.size());
    }

    if (st == tlm::TLM_OK_RESPONSE) {
        c.stat = 0x2U; // DONE
        c.xfer_cnt = c.len;
        if (irq_en) {
            m_irq_stat |= (1U << idx);
        }
    } else {
        c.stat = 0x4U; // ERR
        c.xfer_cnt = 0;
        if (irq_en) {
            m_irq_stat |= (1U << (idx + 4U));
        }
    }
    update_irq();
}

tlm::tlm_response_status k3x_dma::read(const vcml::range& addr, void* data,
                                       const vcml::tlm_sbi& info) {
    uint64_t off = addr.start;
    uint32_t val = 0;

    if (off == GLOBAL_CTRL_OFFSET) {
        val = m_global_ctrl;
    } else if (off == IRQ_STAT_OFFSET) {
        val = m_irq_stat;
    } else if (off == IRQ_MASK_OFFSET) {
        val = m_irq_mask;
    } else if (off >= CH0_SRC_LO_OFFSET && off < CH0_SRC_LO_OFFSET + NUM_CHANNELS * 0x40U) {
        size_t idx = (off - CH0_SRC_LO_OFFSET) / 0x40U;
        uint64_t reg = (off - CH0_SRC_LO_OFFSET) % 0x40U;
        const auto& c = m_ch[idx];
        if (reg == 0x00)
            val = c.src_lo;
        else if (reg == 0x04)
            val = c.src_hi;
        else if (reg == 0x08)
            val = c.dst_lo;
        else if (reg == 0x0C)
            val = c.dst_hi;
        else if (reg == 0x10)
            val = c.len;
        else if (reg == 0x14)
            val = c.ctrl;
        else if (reg == 0x18)
            val = c.stat;
        else if (reg == 0x1C)
            val = c.xfer_cnt;
    }

    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}

tlm::tlm_response_status k3x_dma::write(const vcml::range& addr, const void* data,
                                        const vcml::tlm_sbi& info) {
    uint64_t off = addr.start;
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));

    if (off == GLOBAL_CTRL_OFFSET) {
        if ((val & 0x2U) != 0) {
            reset();
        } else {
            m_global_ctrl = val & 0x1U;
        }
    } else if (off == IRQ_STAT_OFFSET) {
        m_irq_stat &= ~val;
        update_irq();
    } else if (off == IRQ_MASK_OFFSET) {
        m_irq_mask = val & 0xFFU;
        update_irq();
    } else if (off >= CH0_SRC_LO_OFFSET && off < CH0_SRC_LO_OFFSET + NUM_CHANNELS * 0x40U) {
        size_t idx = (off - CH0_SRC_LO_OFFSET) / 0x40U;
        uint64_t reg = (off - CH0_SRC_LO_OFFSET) % 0x40U;
        auto& c = m_ch[idx];
        if (reg == 0x00)
            c.src_lo = val;
        else if (reg == 0x04)
            c.src_hi = val;
        else if (reg == 0x08)
            c.dst_lo = val;
        else if (reg == 0x0C)
            c.dst_hi = val;
        else if (reg == 0x10)
            c.len = val;
        else if (reg == 0x14) {
            c.ctrl = val;
            if ((val & 0x1U) != 0) {
                execute_channel(idx);
            }
        }
    }

    return tlm::TLM_OK_RESPONSE;
}

} // namespace k3x
