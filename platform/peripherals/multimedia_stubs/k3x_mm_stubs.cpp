#include "k3x_mm_stubs.h"
#include <algorithm>
#include <cstring>

namespace k3x {

using namespace k3x::regs::phy_and_mm_stubs;

k3x_vpu_csi_stub::k3x_vpu_csi_stub(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), irq_vpu("irq_vpu"), irq_csi("irq_csi"), m_irq_stat(0) {}

void k3x_vpu_csi_stub::reset() {
    vcml::peripheral::reset();
    m_irq_stat = 0;
    update_irqs();
}

void k3x_vpu_csi_stub::update_irqs() {
    if (irq_vpu.is_bound()) {
        irq_vpu.write((m_irq_stat & 0x1U) != 0);
    }
    if (irq_csi.is_bound()) {
        irq_csi.write((m_irq_stat & 0x2U) != 0);
    }
}

tlm::tlm_response_status k3x_vpu_csi_stub::read(const vcml::range& addr, void* data,
                                                const vcml::tlm_sbi& info) {
    uint32_t val = (addr.start == VPU_IRQ_STAT_OFFSET) ? m_irq_stat : 0U;
    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}

tlm::tlm_response_status k3x_vpu_csi_stub::write(const vcml::range& addr, const void* data,
                                                 const vcml::tlm_sbi& info) {
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));
    if (addr.start == VPU_CMD_OFFSET && val != 0) {
        m_irq_stat |= 0x1U;
    } else if (addr.start == CSI_INJECT_OFFSET && val != 0) {
        m_irq_stat |= 0x2U;
    } else if (addr.start == VPU_IRQ_STAT_OFFSET) {
        m_irq_stat &= ~val;
    }
    update_irqs();
    return tlm::TLM_OK_RESPONSE;
}

k3x_gpu_stub::k3x_gpu_stub(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), irq("irq"), m_irq_stat(0), m_job_cnt(0) {}

void k3x_gpu_stub::reset() {
    vcml::peripheral::reset();
    m_irq_stat = 0;
    m_job_cnt = 0;
    update_irq();
}

void k3x_gpu_stub::update_irq() {
    if (irq.is_bound()) {
        irq.write((m_irq_stat & 0x1U) != 0);
    }
}

tlm::tlm_response_status k3x_gpu_stub::read(const vcml::range& addr, void* data,
                                            const vcml::tlm_sbi& info) {
    uint32_t val = 0;
    if (addr.start == GPU_ID_OFFSET)
        val = GPU_ID_RESET;
    else if (addr.start == GPU_IRQ_STAT_OFFSET)
        val = m_irq_stat;
    else if (addr.start == GPU_JOB_CNT_OFFSET)
        val = m_job_cnt;
    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}

tlm::tlm_response_status k3x_gpu_stub::write(const vcml::range& addr, const void* data,
                                             const vcml::tlm_sbi& info) {
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));
    if (addr.start == GPU_JOB_SUBMIT_OFFSET) {
        ++m_job_cnt;
        m_irq_stat |= 0x1U;
        update_irq();
    } else if (addr.start == GPU_IRQ_STAT_OFFSET) {
        m_irq_stat &= ~val;
        update_irq();
    }
    return tlm::TLM_OK_RESPONSE;
}

} // namespace k3x
