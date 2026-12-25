#pragma once

#include "k3x_cpu_host.h"
#include <cstdint>
#include <vector>

namespace k3x {

class k3x_stub_host : public k3x_cpu_host {
public:
    k3x_stub_host(const sc_core::sc_module_name& nm, size_t cores);
    ~k3x_stub_host() override = default;

    size_t num_cores() const override;
    const char* backend_name() const override;
    void reset_cores() override;

    bool read32(uint64_t addr, uint32_t& val);
    bool write32(uint64_t addr, uint32_t val);
    bool read_buf(uint64_t addr, void* dst, size_t len);
    bool write_buf(uint64_t addr, const void* src, size_t len);
    bool get_dmi(uint64_t addr, tlm::tlm_dmi& dmi);
    bool irq_level(size_t idx) const;
    uint32_t reset_count() const;

protected:
    void gpio_notify(const vcml::gpio_target_socket& socket) override;

private:
    size_t m_cores;
    uint32_t m_reset_count;
    std::vector<bool> m_irq_levels;
};

} // namespace k3x
