#pragma once
// gem5 Host: TLM-2.0 Bridge conforming to gem5 Gem5ToTlmBridge64 / TlmToGem5Bridge64

#include "k3x_cpu_host.h"
#include <string>

namespace k3x {

class k3x_gem5_tlm_host : public k3x_cpu_host {
public:
    vcml::property<std::string> config_ini;
    vcml::property<std::string> coherence_option;

    k3x_gem5_tlm_host(const sc_core::sc_module_name& nm, size_t cores);
    ~k3x_gem5_tlm_host() override = default;

    size_t num_cores() const override;
    const char* backend_name() const override;
    void reset_cores() override;

protected:
    void gpio_notify(const vcml::gpio_target_socket& socket) override;

private:
    size_t m_cores;
    void bridge_thread();
};

} // namespace k3x
