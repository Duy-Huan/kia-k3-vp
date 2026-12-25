#include "k3x_spinlock.h"
#include <algorithm>
#include <cstring>

namespace k3x {

using namespace k3x::regs::spinlock;

k3x_spinlock::k3x_spinlock(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), m_lock_bits(0) {}

void k3x_spinlock::reset() {
    vcml::peripheral::reset();
    m_lock_bits = 0;
}

tlm::tlm_response_status k3x_spinlock::read(const vcml::range& addr, void* data,
                                            const vcml::tlm_sbi& info) {
    uint64_t off = addr.start;
    uint32_t val = 0;

    if (off == SYSSTATUS_OFFSET) {
        val = (static_cast<uint32_t>(NUM_LOCKS) << 16) | 1U;
    } else if (off == LOCK_STATE_OFFSET) {
        val = m_lock_bits;
    } else if (off >= LOCK_0_31_OFFSET && off < LOCK_0_31_OFFSET + NUM_LOCKS * 4U) {
        uint32_t idx = static_cast<uint32_t>((off - LOCK_0_31_OFFSET) / 4U);
        uint32_t mask = 1U << idx;
        if ((m_lock_bits & mask) == 0) {
            m_lock_bits |= mask;
            val = 0U; // acquired
        } else {
            val = 1U; // already taken
        }
    }

    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}

tlm::tlm_response_status k3x_spinlock::write(const vcml::range& addr, const void* data,
                                             const vcml::tlm_sbi& info) {
    uint64_t off = addr.start;
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));

    if (off == SYSCONFIG_OFFSET && (val & 0x2U) != 0) {
        m_lock_bits = 0;
    } else if (off >= LOCK_0_31_OFFSET && off < LOCK_0_31_OFFSET + NUM_LOCKS * 4U) {
        uint32_t idx = static_cast<uint32_t>((off - LOCK_0_31_OFFSET) / 4U);
        if (val == 0U) {
            m_lock_bits &= ~(1U << idx);
        }
    }

    return tlm::TLM_OK_RESPONSE;
}

} // namespace k3x
