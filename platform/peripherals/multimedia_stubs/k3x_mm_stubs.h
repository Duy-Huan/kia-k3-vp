#pragma once
// Standard Ref: V4L2 / DRM Job-Submit Stub Convention (VPU 4K + 4x MIPI-CSI + GPU)

#include "k3x_registers.h"
#include <cstdint>
#include <vcml.h>

namespace k3x {

class k3x_vpu_csi_stub : public vcml::peripheral {
public:
    vcml::tlm_target_socket in;
    vcml::gpio_initiator_socket irq_vpu;
    vcml::gpio_initiator_socket irq_csi;

    explicit k3x_vpu_csi_stub(const sc_core::sc_module_name& nm);
    ~k3x_vpu_csi_stub() override = default;
    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_irq_stat;
    void update_irqs();
};

class k3x_gpu_stub : public vcml::peripheral {
public:
    vcml::tlm_target_socket in;
    vcml::gpio_initiator_socket irq;

    explicit k3x_gpu_stub(const sc_core::sc_module_name& nm);
    ~k3x_gpu_stub() override = default;
    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_irq_stat;
    uint32_t m_job_cnt;
    void update_irq();
};

} // namespace k3x
