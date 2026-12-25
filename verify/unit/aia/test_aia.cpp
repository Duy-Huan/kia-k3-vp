#include "k3x_test_harness.h"
#include "k3x_registers.h"
#include "peripherals/aia/k3x_aia.h"

using namespace k3x;
using namespace k3x::regs::aia;

struct aia_test_bench : public vcml::component {
    vcml::generic::clock clk_src{"clk_src", 100 * vcml::MHz};
    vcml::generic::reset rst_src{"rst_src"};
    vcml::tlm_initiator_socket aplic_out{"aplic_out"};
    vcml::tlm_initiator_socket imsic_out{"imsic_out"};
    vcml::gpio_initiator_array<> src_irq{"src_irq"};
    vcml::gpio_target_array<> hart_irq{"hart_irq"};
    vcml::gpio_target_array<> msi_hart_irq{"msi_hart_irq"};

    k3x_aplic aplic{"aplic", 6};
    k3x_imsic imsic{"imsic", 6};

    aia_test_bench(const sc_core::sc_module_name& nm) : vcml::component(nm) {
        clk_src.clk.bind(clk);
        rst_src.rst.bind(rst);
        clk_src.clk.bind(aplic.clk);
        clk_src.clk.bind(imsic.clk);
        rst_src.rst.bind(aplic.rst);
        rst_src.rst.bind(imsic.rst);

        aplic_out.bind(aplic.in);
        imsic_out.bind(imsic.in);
        aplic.msi_out.bind(imsic.in_msi);

        for (size_t i = 0; i <= 4; ++i) {
            src_irq[i].bind(aplic.irq_in[i]);
        }
        for (size_t h = 0; h < 6; ++h) {
            aplic.irq_out[h].bind(hart_irq[h]);
            imsic.irq_out[h].bind(msi_hart_irq[h]);
        }
    }
};

TEST(K3xAIAUnit, AplicDirectAndMsiDeliveryAndImsic) {
    aia_test_bench tb("tb");
    k3x::test::run_in_sc_thread([&]() {
        auto wr_a = [&](uint64_t off, uint32_t v) {
            ASSERT_EQ(tb.aplic_out.writew(off, v), tlm::TLM_OK_RESPONSE);
        };
        auto rd_a = [&](uint64_t off) {
            uint32_t v = 0;
            EXPECT_EQ(tb.aplic_out.readw(off, v), tlm::TLM_OK_RESPONSE);
            return v;
        };
        auto wr_i = [&](uint64_t off, uint32_t v) {
            ASSERT_EQ(tb.imsic_out.writew(off, v), tlm::TLM_OK_RESPONSE);
        };
        auto rd_i = [&](uint64_t off) {
            uint32_t v = 0;
            EXPECT_EQ(tb.imsic_out.readw(off, v), tlm::TLM_OK_RESPONSE);
            return v;
        };

        // Reset state
        EXPECT_EQ(rd_a(DOMAINCFG_OFFSET), DOMAINCFG_RESET);
        EXPECT_FALSE(tb.hart_irq[0].read());

        // Configure APLIC Direct Mode + IE=1
        wr_a(DOMAINCFG_OFFSET, 0x80000100U);
        // Source 1: level1 (SM=6), Target Hart 0, Priority 1
        wr_a(SOURCECFG_1_OFFSET, 6U);
        wr_a(TARGET_1_OFFSET, (0U << 18) | 1U);
        // Enable source 1 via SETIENUM and enable IDC Hart 0 delivery
        wr_a(SETIENUM_OFFSET, 1U);
        wr_a(IDC_IDELIVERY_OFFSET, 1U);
        wr_a(IDC_ITHRESHOLD_OFFSET, 0U);

        // Raise wired IRQ 1
        tb.src_irq[1].raise();
        sc_core::wait(1, sc_core::SC_US);
        EXPECT_TRUE(tb.hart_irq[0].read());
        EXPECT_EQ(rd_a(IDC_TOPI_OFFSET), (1U << 16) | 1U);
        EXPECT_EQ(rd_a(IN_CLRIP_0_OFFSET) & (1U << 1), (1U << 1));

        // Claim clears pending
        EXPECT_EQ(rd_a(IDC_CLAIMI_OFFSET), (1U << 16) | 1U);
        tb.src_irq[1].lower();
        sc_core::wait(1, sc_core::SC_US);
        EXPECT_FALSE(tb.hart_irq[0].read());
        EXPECT_EQ(rd_a(IDC_TOPI_OFFSET), 0U);

        // Software SETIPNUM / CLRIPNUM / SETIP / CLRIE / SETIE
        wr_a(SETIPNUM_OFFSET, 2U);
        wr_a(SOURCECFG_1_OFFSET + 4U, 1U); // detached
        wr_a(TARGET_1_OFFSET + 4U, (1U << 18) | 2U);
        wr_a(SETIE_0_OFFSET, (1U << 2));
        wr_a(IDC_IDELIVERY_OFFSET + 0x20U, 1U); // Hart 1
        EXPECT_TRUE(tb.hart_irq[1].read());
        wr_a(CLRIPNUM_OFFSET, 2U);
        EXPECT_FALSE(tb.hart_irq[1].read());
        wr_a(SETIP_0_OFFSET, (1U << 2));
        EXPECT_TRUE(tb.hart_irq[1].read());
        wr_a(IN_CLRIP_0_OFFSET, (1U << 2));
        EXPECT_FALSE(tb.hart_irq[1].read());
        wr_a(CLRIE_0_OFFSET, (1U << 2));
        wr_a(CLRIENUM_OFFSET, 1U);

        // Upper bank (32..63) exercise
        wr_a(SETIP_1_OFFSET, 1U);
        wr_a(SETIE_1_OFFSET, 1U);
        wr_a(IN_CLRIP_1_OFFSET, 1U);
        wr_a(CLRIE_1_OFFSET, 1U);

        // Threshold blocking test + prio==0 clamp + register readbacks + invalid IRQ id 0
        tb.src_irq[0].raise();
        sc_core::wait(1, sc_core::SC_US);
        tb.src_irq[0].lower();
        wr_a(SETIENUM_OFFSET, 1U);
        wr_a(TARGET_1_OFFSET, (0U << 18) | 0U); // prio=0 clamped to 1 per AIA spec
        wr_a(SETIPNUM_OFFSET, 1U);
        EXPECT_EQ(rd_a(SOURCECFG_1_OFFSET), 6U);
        EXPECT_NE(rd_a(SETIP_0_OFFSET), 0U);
        EXPECT_EQ(rd_a(SETIP_1_OFFSET), 0U);
        EXPECT_EQ(rd_a(IN_CLRIP_1_OFFSET), 0U);
        EXPECT_NE(rd_a(SETIE_0_OFFSET), 0U);
        EXPECT_EQ(rd_a(SETIE_1_OFFSET), 0U);
        EXPECT_EQ(rd_a(TARGET_1_OFFSET), 0U);
        EXPECT_EQ(rd_a(IDC_IDELIVERY_OFFSET), 1U);
        EXPECT_EQ(rd_a(IDC_ITHRESHOLD_OFFSET), 0U);
        EXPECT_EQ(rd_a(IDC_TOPI_OFFSET), (1U << 16) | 1U);
        wr_a(TARGET_1_OFFSET, (0U << 18) | 5U);
        wr_a(IDC_ITHRESHOLD_OFFSET, 3U); // priority 5 >= threshold 3 => masked
        EXPECT_FALSE(tb.hart_irq[0].read());
        wr_a(IDC_ITHRESHOLD_OFFSET, 0U);
        EXPECT_TRUE(tb.hart_irq[0].read());
        wr_a(CLRIPNUM_OFFSET, 1U);

        // GENMSI -> IMSIC Hart 2 EIID 7
        wr_a(DOMAINCFG_OFFSET, 0x80000104U); // DM=1 MSI mode
        wr_a(GENMSI_OFFSET, (2U << 18) | 7U);
        sc_core::wait(1, sc_core::SC_US);
        EXPECT_TRUE(tb.msi_hart_irq[2].read());
        EXPECT_EQ(rd_i(2U * 0x1000U + IMSIC_TOPEI_OFFSET), (7U << 16) | 7U);
        EXPECT_EQ(rd_i(2U * 0x1000U + IMSIC_EIP0_OFFSET), (1U << 7));

        // Clear MSI via TOPEI write or EIP0 W1C
        wr_i(2U * 0x1000U + IMSIC_EIP0_OFFSET, (1U << 7));
        EXPECT_FALSE(tb.msi_hart_irq[2].read());

        // Direct IMSIC SETEIPNUM_LE on Hart 0 + EIE0 masking & readback
        wr_i(IMSIC_SETEIPNUM_LE_OFFSET, 3U);
        EXPECT_TRUE(tb.msi_hart_irq[0].read());
        wr_i(IMSIC_EIE0_OFFSET, 0U);
        EXPECT_EQ(rd_i(IMSIC_EIE0_OFFSET), 0U);
        EXPECT_FALSE(tb.msi_hart_irq[0].read());
        wr_i(IMSIC_EIE0_OFFSET, 0xFFFFFFFFU);
        EXPECT_TRUE(tb.msi_hart_irq[0].read());
        EXPECT_EQ(rd_i(IMSIC_TOPEI_OFFSET), (3U << 16) | 3U);
        wr_i(IMSIC_EIP0_OFFSET, (1U << 3));
        EXPECT_FALSE(tb.msi_hart_irq[0].read());

        // Edge trigger source via APLIC MSI mode forwarding
        wr_a(SOURCECFG_1_OFFSET + 8U, 4U); // source 3 edge1
        wr_a(TARGET_1_OFFSET + 8U, (3U << 18) | 9U);
        wr_a(SETIENUM_OFFSET, 3U);
        tb.src_irq[3].raise();
        sc_core::wait(1, sc_core::SC_US);
        EXPECT_TRUE(tb.msi_hart_irq[3].read());
        tb.src_irq[3].lower();
        wr_i(3U * 0x1000U + IMSIC_EIP0_OFFSET, (1U << 9));
        EXPECT_FALSE(tb.msi_hart_irq[3].read());

        // Reset clears both
        tb.rst_src.rst.pulse();
        sc_core::wait(1, sc_core::SC_US);
        EXPECT_EQ(rd_a(DOMAINCFG_OFFSET), DOMAINCFG_RESET);
        EXPECT_EQ(rd_i(IMSIC_EIP0_OFFSET), 0U);
    });
}

K3X_SC_GTEST_MAIN()
