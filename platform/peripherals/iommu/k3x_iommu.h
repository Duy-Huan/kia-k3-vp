#pragma once
// Standard Ref: RISC-V IOMMU Architecture Specification v1.0

#include "k3x_registers.h"
#include <cstdint>
#include <vcml.h>

namespace k3x {

class k3x_iommu : public vcml::peripheral {
public:
    vcml::tlm_target_socket in;
    vcml::tlm_target_socket dma_in;
    vcml::tlm_initiator_socket dma_out;
    vcml::gpio_initiator_socket irq;

    explicit k3x_iommu(const sc_core::sc_module_name& nm);
    ~k3x_iommu() override = default;
    void reset() override;

protected:
    unsigned int transport(tlm::tlm_generic_payload& tx, const vcml::tlm_sbi& info,
                           vcml::address_space as) override;
    tlm::tlm_response_status read(const vcml::range& addr, void* data,
                                  const vcml::tlm_sbi& info) override;
    tlm::tlm_response_status write(const vcml::range& addr, const void* data,
                                   const vcml::tlm_sbi& info) override;

private:
    uint32_t m_fctl;
    uint32_t m_ddtp_lo;
    uint32_t m_ddtp_hi;
    uint32_t m_ipsr;
    uint64_t m_fault_addr;
    uint32_t m_tlb_iova;
    uint32_t m_tlb_pa;
    uint32_t m_tlb_size;
    uint32_t m_tlb_ctrl;

    void raise_fault(uint64_t iova);
    void update_irq();
};

} // namespace k3x
