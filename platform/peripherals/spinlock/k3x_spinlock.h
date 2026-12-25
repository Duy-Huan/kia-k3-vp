#pragma once
// Standard Ref: Linux Kernel hwspinlock / TI OMAP Hardware Spinlock Specification

#include "k3x_registers.h"
#include <vcml.h>

namespace k3x {

class k3x_spinlock : public vcml::peripheral {
public:
    static constexpr size_t NUM_LOCKS = 32;

    vcml::tlm_target_socket in;

    explicit k3x_spinlock(const sc_core::sc_module_name& nm);
    ~k3x_spinlock() override = default;

    void reset() override;

protected:
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_lock_bits;
};

} // namespace k3x
