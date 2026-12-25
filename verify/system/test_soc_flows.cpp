#include "k3x_test_harness.h"
#include "k3x_memory_map.h"
#include "k3x_irq_map.h"
#include "k3x_registers.h"
#include "k3x_stub_host.h"
#include "soc/k3x_soc.h"

using namespace k3x;
using namespace k3x::memmap;
using namespace k3x::irqmap;

TEST(K3xSystemSoc, FullSocMemoryDmiDmaAiaMailboxIommuCiphersDpu) {
    k3x_soc soc("k3x");
    k3x::test::run_in_sc_thread([&]() {
        auto* ap = dynamic_cast<k3x_stub_host*>(soc.ap_host());
        auto* rt = dynamic_cast<k3x_stub_host*>(soc.rt24_host());
        ASSERT_NE(ap, nullptr);
        ASSERT_NE(rt, nullptr);
        EXPECT_EQ(ap->num_cores(), 6U);
        EXPECT_EQ(rt->num_cores(), 1U);
        EXPECT_STREQ(ap->backend_name(), "STUB");

        // 1. DMI Fast-Path on SRAM, Cluster C/D TCM, and LPDDR
        tlm::tlm_dmi dmi;
        EXPECT_TRUE(ap->get_dmi(INT_SRAM_BASE, dmi));
        EXPECT_TRUE(ap->get_dmi(TCM_CLUSTER_C_BASE, dmi));
        EXPECT_TRUE(ap->get_dmi(TCM_CLUSTER_D_BASE, dmi));
        EXPECT_TRUE(ap->get_dmi(LPDDR_BASE, dmi));
        EXPECT_TRUE(ap->get_dmi(BOOT_ROM_BASE, dmi));

        // Write/Read across TCM & LPDDR
        ASSERT_TRUE(ap->write32(TCM_CLUSTER_C_BASE + 0x40, 0xAA11BB22U));
        uint32_t v = 0;
        ASSERT_TRUE(ap->read32(TCM_CLUSTER_C_BASE + 0x40, v));
        EXPECT_EQ(v, 0xAA11BB22U);

        // 2. End-to-end DMA: SRAM -> LPDDR + AIA APLIC IRQ -> AP Hart 0
        ASSERT_TRUE(ap->write32(AIA_APLIC_M_BASE + regs::aia::DOMAINCFG_OFFSET, 0x80000100U));
        ASSERT_TRUE(ap->write32(AIA_APLIC_M_BASE + AP_IRQ_SYSCTL_DMA * 4U, 6U)); // level1
        ASSERT_TRUE(
            ap->write32(AIA_APLIC_M_BASE + 0x3000U + AP_IRQ_SYSCTL_DMA * 4U, 1U)); // Hart 0, prio 1
        ASSERT_TRUE(ap->write32(AIA_APLIC_M_BASE + regs::aia::SETIENUM_OFFSET, AP_IRQ_SYSCTL_DMA));
        ASSERT_TRUE(ap->write32(AIA_APLIC_M_BASE + regs::aia::IDC_IDELIVERY_OFFSET, 1U));

        ASSERT_TRUE(ap->write32(INT_SRAM_BASE + 0x200, 0xDEADC0DEU));
        ASSERT_TRUE(
            ap->write32(SYSTEM_DMA_BASE + regs::dma::CH0_SRC_LO_OFFSET, INT_SRAM_BASE + 0x200));
        ASSERT_TRUE(
            ap->write32(SYSTEM_DMA_BASE + regs::dma::CH0_DST_LO_OFFSET, LPDDR_BASE + 0x400));
        ASSERT_TRUE(ap->write32(SYSTEM_DMA_BASE + regs::dma::CH0_LEN_OFFSET, 4U));
        ASSERT_TRUE(ap->write32(SYSTEM_DMA_BASE + regs::dma::CH0_CTRL_OFFSET, 0x3U));
        sc_core::wait(1, sc_core::SC_US);

        ASSERT_TRUE(ap->read32(LPDDR_BASE + 0x400, v));
        EXPECT_EQ(v, 0xDEADC0DEU);
        EXPECT_TRUE(ap->irq_level(0));
        ASSERT_TRUE(ap->read32(AIA_APLIC_M_BASE + regs::aia::IDC_CLAIMI_OFFSET, v));
        EXPECT_EQ(v >> 16, AP_IRQ_SYSCTL_DMA);
        ASSERT_TRUE(ap->write32(SYSTEM_DMA_BASE + regs::dma::IRQ_STAT_OFFSET, 0x1U));
        EXPECT_FALSE(ap->irq_level(0));

        // 3. AP <-> RT24 IPC via Mailbox + Hardware Spinlock
        ASSERT_TRUE(ap->read32(SPINLOCK_BASE + regs::spinlock::LOCK_0_31_OFFSET, v));
        EXPECT_EQ(v, 0U); // AP acquired lock 0
        ASSERT_TRUE(rt->read32(SPINLOCK_BASE + regs::spinlock::LOCK_0_31_OFFSET, v));
        EXPECT_EQ(v, 1U); // RT24 sees lock 0 busy
        ASSERT_TRUE(
            ap->write32(SPINLOCK_BASE + regs::spinlock::LOCK_0_31_OFFSET, 0U)); // AP releases
        ASSERT_TRUE(rt->read32(SPINLOCK_BASE + regs::spinlock::LOCK_0_31_OFFSET, v));
        EXPECT_EQ(v, 0U); // RT24 now acquires lock 0

        ASSERT_TRUE(ap->write32(MAILBOX_BASE + regs::mailbox::MSG_AP2RT_OFFSET, 0x20270001U));
        ASSERT_TRUE(ap->write32(MAILBOX_BASE + regs::mailbox::DOORBELL_OFFSET, 0x1U));
        ASSERT_TRUE(rt->read32(MAILBOX_BASE + regs::mailbox::MSG_AP2RT_OFFSET, v));
        EXPECT_EQ(v, 0x20270001U);
        ASSERT_TRUE(rt->write32(MAILBOX_BASE + regs::mailbox::IRQ_STAT_OFFSET, 0x1U));

        // 4. Crypto SHA-256 + DPU0 Framebuffer Scanout over Main Fabrix
        const char txt[] = "abc";
        char rb[4] = {};
        ASSERT_TRUE(ap->write_buf(LPDDR_BASE + 0x1000, txt, 3));
        ASSERT_TRUE(ap->read_buf(LPDDR_BASE + 0x1000, rb, 3));
        EXPECT_EQ(std::string(rb, 3), "abc");
        ASSERT_TRUE(ap->write32(CIPHERS_BASE + regs::ciphers::SRC_LO_OFFSET, LPDDR_BASE + 0x1000));
        ASSERT_TRUE(ap->write32(CIPHERS_BASE + regs::ciphers::DATA_LEN_OFFSET, 3U));
        ASSERT_TRUE(ap->write32(CIPHERS_BASE + regs::ciphers::CTRL_OFFSET, (2U << 1) | 1U));
        ASSERT_TRUE(ap->read32(CIPHERS_BASE + regs::ciphers::DIGEST_0_7_OFFSET, v));
        EXPECT_EQ(v, 0xBA7816BFU);

        ASSERT_TRUE(ap->write32(DPU0_BASE + regs::dpu::WIDTH_OFFSET, 2U));
        ASSERT_TRUE(ap->write32(DPU0_BASE + regs::dpu::HEIGHT_OFFSET, 2U));
        ASSERT_TRUE(ap->write32(DPU0_BASE + regs::dpu::FB_ADDR_LO_OFFSET, LPDDR_BASE + 0x1000));
        ASSERT_TRUE(ap->write32(DPU0_BASE + regs::dpu::CTRL_OFFSET, 0x3U));
        ASSERT_TRUE(ap->write32(DPU0_BASE + regs::dpu::TRIGGER_SCAN_OFFSET, 1U));
        ASSERT_TRUE(ap->read32(DPU0_BASE + regs::dpu::FRAME_CNT_OFFSET, v));
        EXPECT_EQ(v, 1U);

        // 5. Exercise stub reset_cores and out-of-range irq_level
        ap->reset_cores();
        EXPECT_EQ(ap->reset_count(), 1U);
        EXPECT_FALSE(ap->irq_level(999U));
    });
}

K3X_SC_GTEST_MAIN()
