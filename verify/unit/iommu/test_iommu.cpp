#include "k3x_test_harness.h"
#include "k3x_registers.h"
#include "peripherals/iommu/k3x_iommu.h"

using namespace k3x;
using namespace k3x::regs::iommu;

struct iommu_bench : public vcml::component {
    vcml::generic::clock clk_src{"clk_src", 100 * vcml::MHz};
    vcml::generic::reset rst_src{"rst_src"};
    vcml::tlm_initiator_socket reg_out{"reg_out"};
    vcml::tlm_initiator_socket dev_dma{"dev_dma"};
    vcml::gpio_target_array<> irq_in{"irq_in"};
    vcml::generic::memory ram{"ram", 64 * vcml::KiB};
    k3x_iommu dut{"iommu"};

    iommu_bench(const sc_core::sc_module_name& nm) : vcml::component(nm) {
        clk_src.clk.bind(clk);
        rst_src.rst.bind(rst);
        clk_src.clk.bind(ram.clk);
        clk_src.clk.bind(dut.clk);
        rst_src.rst.bind(ram.rst);
        rst_src.rst.bind(dut.rst);
        reg_out.bind(dut.in);
        dev_dma.bind(dut.dma_in);
        dut.dma_out.bind(ram.in);
        dut.irq.bind(irq_in[0]);
    }
};

TEST(K3xIommuUnit, OffBypassTranslateAndPermissionFault) {
    iommu_bench tb("tb");
    k3x::test::run_in_sc_thread([&]() {
        auto wr = [&](uint64_t off, uint32_t v) {
            ASSERT_EQ(tb.reg_out.writew(off, v), tlm::TLM_OK_RESPONSE);
        };
        auto rd = [&](uint64_t off) {
            uint32_t v = 0;
            EXPECT_EQ(tb.reg_out.readw(off, v), tlm::TLM_OK_RESPONSE);
            return v;
        };

        // Capabilities & reset
        EXPECT_EQ(rd(CAPABILITIES_LO_OFFSET), CAPABILITIES_LO_RESET);
        EXPECT_EQ(rd(CAPABILITIES_HI_OFFSET), CAPABILITIES_HI_RESET);

        // Mode 0 (Off): transactions fault and raise FIP IRQ
        uint32_t tmp = 0x12345678U;
        EXPECT_EQ(tb.dev_dma.writew(0x100, tmp), tlm::TLM_ADDRESS_ERROR_RESPONSE);
        EXPECT_TRUE(tb.irq_in[0].read());
        EXPECT_EQ(rd(IPSR_OFFSET), 0x2U);
        EXPECT_EQ(rd(FAULT_ADDR_LO_OFFSET), 0x100U);
        wr(IPSR_OFFSET, 0x2U);
        EXPECT_FALSE(tb.irq_in[0].read());

        // Mode 1 (Bare/Bypass): IOVA == PA
        wr(DDTP_LO_OFFSET, 0x1U);
        EXPECT_EQ(tb.dev_dma.writew(0x100, tmp), tlm::TLM_OK_RESPONSE);
        uint32_t val = 0;
        EXPECT_EQ(tb.dev_dma.readw(0x100, val), tlm::TLM_OK_RESPONSE);
        EXPECT_EQ(val, 0x12345678U);

        // Mode 2 (1LVL Translated): remap IOVA 0x80000..0x80FFF -> PA 0x2000..0x2FFF (RW)
        wr(FCTL_OFFSET, 0x2U);
        wr(DDTP_LO_OFFSET, 0x2U);
        wr(DDTP_HI_OFFSET, 0x0U);
        wr(TLB_IOVA_BASE_OFFSET, 0x80000U);
        wr(TLB_PA_BASE_OFFSET, 0x2000U);
        wr(TLB_SIZE_OFFSET, 0x1000U);
        wr(TLB_CTRL_OFFSET, 0x7U); // VALID | WRITE_ALLOW | READ_ALLOW
        EXPECT_EQ(rd(FCTL_OFFSET), 0x2U);
        EXPECT_EQ(rd(DDTP_HI_OFFSET), 0x0U);
        EXPECT_EQ(rd(FAULT_ADDR_HI_OFFSET), 0x0U);
        EXPECT_EQ(rd(TLB_IOVA_BASE_OFFSET), 0x80000U);
        EXPECT_EQ(rd(TLB_PA_BASE_OFFSET), 0x2000U);
        EXPECT_EQ(rd(TLB_SIZE_OFFSET), 0x1000U);
        EXPECT_EQ(rd(TLB_CTRL_OFFSET), 0x7U);

        uint32_t magic = 0xCAFE1234U;
        EXPECT_EQ(tb.dev_dma.writew(0x80020, magic), tlm::TLM_OK_RESPONSE);
        // Verify via Bypass that PA 0x2020 holds magic
        wr(DDTP_LO_OFFSET, 0x1U);
        EXPECT_EQ(tb.dev_dma.readw(0x2020, val), tlm::TLM_OK_RESPONSE);
        EXPECT_EQ(val, magic);

        // Read-only permission fault on write
        wr(DDTP_LO_OFFSET, 0x2U);
        wr(TLB_CTRL_OFFSET, 0x5U); // VALID | READ_ALLOW (no WRITE_ALLOW)
        EXPECT_EQ(tb.dev_dma.readw(0x80020, val), tlm::TLM_OK_RESPONSE);
        EXPECT_EQ(val, magic);
        EXPECT_EQ(tb.dev_dma.writew(0x80020, magic), tlm::TLM_ADDRESS_ERROR_RESPONSE);
        EXPECT_TRUE(tb.irq_in[0].read());
        wr(IPSR_OFFSET, 0x2U);

        // Out-of-range IOVA fault
        EXPECT_EQ(tb.dev_dma.readw(0x90000, val), tlm::TLM_ADDRESS_ERROR_RESPONSE);
        EXPECT_EQ(rd(FAULT_ADDR_LO_OFFSET), 0x90000U);
        wr(IPSR_OFFSET, 0x2U);

        tb.rst_src.rst.pulse();
        sc_core::wait(1, sc_core::SC_US);
        EXPECT_EQ(rd(DDTP_LO_OFFSET), 0U);
    });
}

K3X_SC_GTEST_MAIN()
