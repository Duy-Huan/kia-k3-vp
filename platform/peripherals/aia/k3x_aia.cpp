#include "k3x_aia.h"
#include <algorithm>
#include <cstring>

namespace k3x {

using namespace k3x::regs::aia;

k3x_aplic::k3x_aplic(const sc_core::sc_module_name& nm, size_t num_harts)
    : vcml::peripheral(nm), in("in"), msi_out("msi_out"), irq_in("irq_in"), irq_out("irq_out"),
      m_num_harts(std::min(num_harts, MAX_HARTS)), m_domaincfg(DOMAINCFG_RESET), m_sourcecfg{},
      m_target{}, m_pending(0), m_enabled(0), m_input_raw(0), m_idelivery{}, m_ithreshold{} {
    m_target.fill(1);
}

void k3x_aplic::reset() {
    vcml::peripheral::reset();
    m_domaincfg = DOMAINCFG_RESET;
    m_sourcecfg.fill(0);
    m_target.fill(1);
    m_pending = 0;
    m_enabled = 0;
    m_input_raw = 0;
    m_idelivery.fill(0);
    m_ithreshold.fill(0);
    update_outputs();
}

void k3x_aplic::send_msi(uint32_t hart, uint32_t eiid) {
    if (hart < m_num_harts && eiid > 0 && eiid < 32 && msi_out.is_bound()) {
        uint64_t addr = static_cast<uint64_t>(hart) * 0x1000ULL + IMSIC_SETEIPNUM_LE_OFFSET;
        msi_out.writew(addr, eiid);
    }
}

uint32_t k3x_aplic::top_interrupt(size_t hart) const {
    if ((m_domaincfg & 0x100U) == 0 || (m_domaincfg & 0x4U) != 0) {
        return 0;
    }
    if (hart >= m_num_harts || m_idelivery[hart] == 0) {
        return 0;
    }
    uint32_t best_id = 0;
    uint32_t best_prio = 0x100U;
    uint32_t thresh = m_ithreshold[hart];

    for (uint32_t id = 1; id < MAX_IRQS; ++id) {
        uint64_t bit = 1ULL << id;
        if ((m_pending & m_enabled & bit) == 0) {
            continue;
        }
        uint32_t target_hart = (m_target[id] >> 18) & 0x3FFFU;
        uint32_t prio = m_target[id] & 0xFFU;
        if (prio == 0) {
            prio = 1;
        }
        if (target_hart != hart) {
            continue;
        }
        if (thresh != 0 && prio >= thresh) {
            continue;
        }
        if (prio < best_prio) {
            best_prio = prio;
            best_id = id;
        }
    }
    return best_id ? ((best_id << 16) | best_prio) : 0;
}

void k3x_aplic::update_outputs() {
    bool msi_mode = (m_domaincfg & 0x4U) != 0;
    bool ie = (m_domaincfg & 0x100U) != 0;
    if (msi_mode && ie) {
        for (uint32_t id = 1; id < MAX_IRQS; ++id) {
            uint64_t bit = 1ULL << id;
            if ((m_pending & m_enabled & bit) != 0) {
                uint32_t hart = (m_target[id] >> 18) & 0x3FFFU;
                uint32_t eiid = m_target[id] & 0x7FFU;
                m_pending &= ~bit;
                send_msi(hart, eiid);
            }
        }
    }
    for (size_t h = 0; h < m_num_harts; ++h) {
        if (irq_out.exists(h)) {
            irq_out[h].write(top_interrupt(h) != 0);
        }
    }
}

void k3x_aplic::gpio_notify(const vcml::gpio_target_socket& socket) {
    size_t id = irq_in.index_of(socket);
    if (id == 0 || id >= MAX_IRQS) {
        return;
    }
    bool high = socket.read();
    uint64_t bit = 1ULL << id;
    bool prev = (m_input_raw & bit) != 0;
    if (high) {
        m_input_raw |= bit;
    } else {
        m_input_raw &= ~bit;
    }
    uint32_t sm = m_sourcecfg[id] & 0x7U;
    if ((sm == 6U && high) || (sm == 4U && high && !prev)) {
        m_pending |= bit;
    } else if (sm == 6U && !high) {
        m_pending &= ~bit;
    }
    update_outputs();
}

tlm::tlm_response_status k3x_aplic::read(const vcml::range& addr, void* data,
                                         const vcml::tlm_sbi& info) {
    uint64_t off = addr.start;
    uint32_t val = 0;

    if (off == DOMAINCFG_OFFSET) {
        val = m_domaincfg;
    } else if (off >= SOURCECFG_1_OFFSET && off < SOURCECFG_1_OFFSET + (MAX_IRQS - 1) * 4) {
        val = m_sourcecfg[off / 4];
    } else if (off == SETIP_0_OFFSET) {
        val = static_cast<uint32_t>(m_pending & 0xFFFFFFFFULL);
    } else if (off == SETIP_1_OFFSET) {
        val = static_cast<uint32_t>(m_pending >> 32);
    } else if (off == IN_CLRIP_0_OFFSET) {
        val = static_cast<uint32_t>(m_input_raw & 0xFFFFFFFFULL);
    } else if (off == IN_CLRIP_1_OFFSET) {
        val = static_cast<uint32_t>(m_input_raw >> 32);
    } else if (off == SETIE_0_OFFSET) {
        val = static_cast<uint32_t>(m_enabled & 0xFFFFFFFFULL);
    } else if (off == SETIE_1_OFFSET) {
        val = static_cast<uint32_t>(m_enabled >> 32);
    } else if (off >= TARGET_1_OFFSET && off < TARGET_1_OFFSET + (MAX_IRQS - 1) * 4) {
        val = m_target[(off - 0x3000U) / 4];
    } else if (off >= IDC_IDELIVERY_OFFSET && off < IDC_IDELIVERY_OFFSET + m_num_harts * 0x20U) {
        size_t hart = (off - IDC_IDELIVERY_OFFSET) / 0x20U;
        uint64_t reg = (off - IDC_IDELIVERY_OFFSET) % 0x20U;
        if (reg == 0x00) {
            val = m_idelivery[hart];
        } else if (reg == 0x08) {
            val = m_ithreshold[hart];
        } else if (reg == 0x18) {
            val = top_interrupt(hart);
        } else if (reg == 0x1C) {
            val = top_interrupt(hart);
            uint32_t id = val >> 16;
            if (id > 0 && id < MAX_IRQS) {
                m_pending &= ~(1ULL << id);
                update_outputs();
            }
        }
    }

    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}

tlm::tlm_response_status k3x_aplic::write(const vcml::range& addr, const void* data,
                                          const vcml::tlm_sbi& info) {
    uint64_t off = addr.start;
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));

    if (off == DOMAINCFG_OFFSET) {
        m_domaincfg = 0x80000000U | (val & 0x00000105U);
    } else if (off >= SOURCECFG_1_OFFSET && off < SOURCECFG_1_OFFSET + (MAX_IRQS - 1) * 4) {
        m_sourcecfg[off / 4] = val & 0x7U;
    } else if (off == SETIP_0_OFFSET) {
        m_pending |= static_cast<uint64_t>(val);
    } else if (off == SETIP_1_OFFSET) {
        m_pending |= static_cast<uint64_t>(val) << 32;
    } else if (off == SETIPNUM_OFFSET && val > 0 && val < MAX_IRQS) {
        m_pending |= (1ULL << val);
    } else if (off == IN_CLRIP_0_OFFSET) {
        m_pending &= ~static_cast<uint64_t>(val);
    } else if (off == IN_CLRIP_1_OFFSET) {
        m_pending &= ~(static_cast<uint64_t>(val) << 32);
    } else if (off == CLRIPNUM_OFFSET && val > 0 && val < MAX_IRQS) {
        m_pending &= ~(1ULL << val);
    } else if (off == SETIE_0_OFFSET) {
        m_enabled |= static_cast<uint64_t>(val);
    } else if (off == SETIE_1_OFFSET) {
        m_enabled |= static_cast<uint64_t>(val) << 32;
    } else if (off == SETIENUM_OFFSET && val > 0 && val < MAX_IRQS) {
        m_enabled |= (1ULL << val);
    } else if (off == CLRIE_0_OFFSET) {
        m_enabled &= ~static_cast<uint64_t>(val);
    } else if (off == CLRIE_1_OFFSET) {
        m_enabled &= ~(static_cast<uint64_t>(val) << 32);
    } else if (off == CLRIENUM_OFFSET && val > 0 && val < MAX_IRQS) {
        m_enabled &= ~(1ULL << val);
    } else if (off == GENMSI_OFFSET) {
        send_msi((val >> 18) & 0x3FFFU, val & 0x7FFU);
    } else if (off >= TARGET_1_OFFSET && off < TARGET_1_OFFSET + (MAX_IRQS - 1) * 4) {
        m_target[(off - 0x3000U) / 4] = val;
    } else if (off >= IDC_IDELIVERY_OFFSET && off < IDC_IDELIVERY_OFFSET + m_num_harts * 0x20U) {
        size_t hart = (off - IDC_IDELIVERY_OFFSET) / 0x20U;
        uint64_t reg = (off - IDC_IDELIVERY_OFFSET) % 0x20U;
        if (reg == 0x00) {
            m_idelivery[hart] = val & 1U;
        } else if (reg == 0x08) {
            m_ithreshold[hart] = val & 0xFFU;
        }
    }

    update_outputs();
    return tlm::TLM_OK_RESPONSE;
}

// -----------------------------------------------------------------------------
// RISC-V AIA IMSIC (Chapter 3)
// -----------------------------------------------------------------------------
k3x_imsic::k3x_imsic(const sc_core::sc_module_name& nm, size_t num_harts)
    : vcml::peripheral(nm), in("in"), in_msi("in_msi"), irq_out("irq_out"),
      m_num_harts(std::min(num_harts, MAX_HARTS)), m_eip0{}, m_eie0{} {
    m_eie0.fill(IMSIC_EIE0_RESET);
}

void k3x_imsic::reset() {
    vcml::peripheral::reset();
    m_eip0.fill(0);
    m_eie0.fill(IMSIC_EIE0_RESET);
    for (size_t h = 0; h < m_num_harts; ++h) {
        update_hart_irq(h);
    }
}

uint32_t k3x_imsic::top_eiid(size_t hart) const {
    uint32_t active = m_eip0[hart] & m_eie0[hart];
    for (uint32_t i = 1; i < 32; ++i) {
        if ((active & (1U << i)) != 0) {
            return (i << 16) | i;
        }
    }
    return 0;
}

void k3x_imsic::update_hart_irq(size_t hart) {
    if (irq_out.exists(hart)) {
        irq_out[hart].write(top_eiid(hart) != 0);
    }
}

tlm::tlm_response_status k3x_imsic::read(const vcml::range& addr, void* data,
                                         const vcml::tlm_sbi& info) {
    size_t hart = addr.start / 0x1000U;
    uint64_t reg = addr.start % 0x1000U;
    uint32_t val = 0;
    if (hart < m_num_harts) {
        if (reg == IMSIC_EIP0_OFFSET) {
            val = m_eip0[hart];
        } else if (reg == IMSIC_EIE0_OFFSET) {
            val = m_eie0[hart];
        } else if (reg == IMSIC_TOPEI_OFFSET) {
            val = top_eiid(hart);
        }
    }
    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}

tlm::tlm_response_status k3x_imsic::write(const vcml::range& addr, const void* data,
                                          const vcml::tlm_sbi& info) {
    size_t hart = addr.start / 0x1000U;
    uint64_t reg = addr.start % 0x1000U;
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));
    if (hart < m_num_harts) {
        if (reg == IMSIC_SETEIPNUM_LE_OFFSET && val > 0 && val < 32) {
            m_eip0[hart] |= (1U << val);
        } else if (reg == IMSIC_EIP0_OFFSET) {
            m_eip0[hart] &= ~val;
        } else if (reg == IMSIC_EIE0_OFFSET) {
            m_eie0[hart] = val;
        }
        update_hart_irq(hart);
    }
    return tlm::TLM_OK_RESPONSE;
}

} // namespace k3x
