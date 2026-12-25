#include "k3x_iommu.h"
#include <algorithm>
#include <cstring>

namespace k3x {

using namespace k3x::regs::iommu;

k3x_iommu::k3x_iommu(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in", vcml::VCML_AS_DEFAULT),
      dma_in("dma_in", vcml::VCML_AS_DEFAULT + 1), dma_out("dma_out"), irq("irq"), m_fctl(0),
      m_ddtp_lo(0), m_ddtp_hi(0), m_ipsr(0), m_fault_addr(0), m_tlb_iova(0), m_tlb_pa(0),
      m_tlb_size(0), m_tlb_ctrl(0) {}

void k3x_iommu::reset() {
    vcml::peripheral::reset();
    m_fctl = 0;
    m_ddtp_lo = 0;
    m_ddtp_hi = 0;
    m_ipsr = 0;
    m_fault_addr = 0;
    m_tlb_iova = 0;
    m_tlb_pa = 0;
    m_tlb_size = 0;
    m_tlb_ctrl = 0;
    update_irq();
}

void k3x_iommu::update_irq() {
    if (irq.is_bound()) {
        irq.write(m_ipsr != 0);
    }
}

void k3x_iommu::raise_fault(uint64_t iova) {
    m_fault_addr = iova;
    m_ipsr |= 0x2U; // FIP
    update_irq();
}

unsigned int k3x_iommu::transport(tlm::tlm_generic_payload& tx, const vcml::tlm_sbi& info,
                                  vcml::address_space as) {
    if (as == vcml::VCML_AS_DEFAULT) {
        return vcml::peripheral::transport(tx, info, as);
    }

    uint64_t iova = tx.get_address();
    uint32_t mode = m_ddtp_lo & 0xFU;
    if (mode == 0U) {
        raise_fault(iova);
        tx.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
        return 0;
    }

    uint64_t pa = iova;
    if (mode >= 2U) {
        bool valid = (m_tlb_ctrl & 0x1U) != 0;
        bool allow_w = (m_tlb_ctrl & 0x2U) != 0;
        bool allow_r = (m_tlb_ctrl & 0x4U) != 0;
        bool in_win = (iova >= m_tlb_iova) && (iova + tx.get_data_length() <=
                                               static_cast<uint64_t>(m_tlb_iova) + m_tlb_size);
        bool perm_ok = tx.is_write() ? allow_w : allow_r;
        if (!valid || !in_win || !perm_ok) {
            raise_fault(iova);
            tx.set_response_status(tlm::TLM_ADDRESS_ERROR_RESPONSE);
            return 0;
        }
        pa = static_cast<uint64_t>(m_tlb_pa) + (iova - m_tlb_iova);
    }

    tx.set_address(pa);
    unsigned int n = dma_out.send(tx, info);
    tx.set_address(iova);
    return n;
}

tlm::tlm_response_status k3x_iommu::read(const vcml::range& addr, void* data,
                                         const vcml::tlm_sbi& info) {
    uint64_t off = addr.start;
    uint32_t val = 0;
    if (off == CAPABILITIES_LO_OFFSET)
        val = CAPABILITIES_LO_RESET;
    else if (off == CAPABILITIES_HI_OFFSET)
        val = CAPABILITIES_HI_RESET;
    else if (off == FCTL_OFFSET)
        val = m_fctl;
    else if (off == DDTP_LO_OFFSET)
        val = m_ddtp_lo;
    else if (off == DDTP_HI_OFFSET)
        val = m_ddtp_hi;
    else if (off == IPSR_OFFSET)
        val = m_ipsr;
    else if (off == FAULT_ADDR_LO_OFFSET)
        val = static_cast<uint32_t>(m_fault_addr & 0xFFFFFFFFULL);
    else if (off == FAULT_ADDR_HI_OFFSET)
        val = static_cast<uint32_t>(m_fault_addr >> 32);
    else if (off == TLB_IOVA_BASE_OFFSET)
        val = m_tlb_iova;
    else if (off == TLB_PA_BASE_OFFSET)
        val = m_tlb_pa;
    else if (off == TLB_SIZE_OFFSET)
        val = m_tlb_size;
    else if (off == TLB_CTRL_OFFSET)
        val = m_tlb_ctrl;
    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}

tlm::tlm_response_status k3x_iommu::write(const vcml::range& addr, const void* data,
                                          const vcml::tlm_sbi& info) {
    uint64_t off = addr.start;
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));
    if (off == FCTL_OFFSET)
        m_fctl = val;
    else if (off == DDTP_LO_OFFSET)
        m_ddtp_lo = val;
    else if (off == DDTP_HI_OFFSET)
        m_ddtp_hi = val;
    else if (off == IPSR_OFFSET) {
        m_ipsr &= ~val;
        update_irq();
    } else if (off == TLB_IOVA_BASE_OFFSET)
        m_tlb_iova = val;
    else if (off == TLB_PA_BASE_OFFSET)
        m_tlb_pa = val;
    else if (off == TLB_SIZE_OFFSET)
        m_tlb_size = val;
    else if (off == TLB_CTRL_OFFSET)
        m_tlb_ctrl = val;
    return tlm::TLM_OK_RESPONSE;
}

} // namespace k3x
