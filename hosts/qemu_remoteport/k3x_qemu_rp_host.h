#pragma once
// Option B: Out-of-Process Xilinx libsystemctlm-soc Remote-Port Host

#include "k3x_cpu_host.h"
#include <memory>
#include <string>

class remoteport_tlm;
class remoteport_tlm_memory_master;

namespace k3x {

class k3x_qemu_rp_host : public k3x_cpu_host {
public:
    vcml::property<std::string> rp_socket;
    vcml::property<bool> standalone_smoke;

    k3x_qemu_rp_host(const sc_core::sc_module_name& nm, size_t cores);
    ~k3x_qemu_rp_host() override;

    size_t num_cores() const override;
    const char* backend_name() const override;
    void reset_cores() override;

protected:
    void gpio_notify(const vcml::gpio_target_socket& socket) override;

private:
    size_t m_cores;
    std::unique_ptr<remoteport_tlm> m_rp;
    std::unique_ptr<remoteport_tlm_memory_master> m_rp_master;
    void smoke_thread();
};

} // namespace k3x
