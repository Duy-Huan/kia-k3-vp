#pragma once
// Option A: In-Process QEMU OCX/DMI Host Interface implementation for K3x VP

#include "k3x_cpu_host.h"
#include <string>

namespace k3x {

class k3x_qemu_ocx_host : public k3x_cpu_host {
public:
    vcml::property<std::string> elf;
    vcml::property<uint32_t> gdb_port;
    vcml::property<bool> dmi_enable;

    k3x_qemu_ocx_host(const sc_core::sc_module_name& nm, size_t cores);
    ~k3x_qemu_ocx_host() override = default;

    size_t num_cores() const override;
    const char* backend_name() const override;
    void reset_cores() override;

protected:
    void end_of_elaboration() override;
    void gpio_notify(const vcml::gpio_target_socket& socket) override;

private:
    size_t m_cores;
    bool m_dmi_ready;
    void run_thread();
};

} // namespace k3x
