#pragma once
// Fixed hardware abstraction interface between k3x_soc and all CPU Host backends.
// Backends: STUB | OCX (QEMU Option A) | REMOTE_PORT (QEMU Option B) | GEM5 (gem5 TLM-2.0)
// Rule: NEVER use #ifdef backend branches inside platform/soc/k3x_soc.cpp.

#include <cstddef>
#include <cstdint>
#include <memory>
#include <systemc>
#include <vcml.h>

namespace k3x {

class k3x_cpu_host : public vcml::component {
public:
    vcml::tlm_initiator_socket data;
    vcml::tlm_initiator_socket insn;
    vcml::gpio_target_array<> irq;

    explicit k3x_cpu_host(const sc_core::sc_module_name& nm)
        : vcml::component(nm), data("data"), insn("insn"), irq("irq") {}

    ~k3x_cpu_host() override = default;

    virtual size_t num_cores() const = 0;
    virtual const char* backend_name() const = 0;
    virtual void reset_cores() = 0;
};

// Link-time factory functions implemented by the selected K3X_CPU_BACKEND library.
std::unique_ptr<k3x_cpu_host> create_ap_cpu_host(const sc_core::sc_module_name& nm);
std::unique_ptr<k3x_cpu_host> create_rt24_cpu_host(const sc_core::sc_module_name& nm);

} // namespace k3x
