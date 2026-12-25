#include "k3x_test_harness.h"
#include "k3x_memory_map.h"
#include "k3x_registers.h"
#include "k3x_stub_host.h"
#include "soc/k3x_soc.h"

using namespace k3x;
using namespace k3x::memmap;

// Permanent Regression Suite: Golden Reset Values & Unmapped Address Fault Protection
TEST(K3xRegressionGolden, AllIpResetValuesAndUnmappedFaults) {
    k3x_soc soc("k3x_reg");
    k3x::test::run_in_sc_thread([&]() {
        auto* ap = dynamic_cast<k3x_stub_host*>(soc.ap_host());
        ASSERT_NE(ap, nullptr);

        auto check_rst = [&](uint64_t addr, uint32_t expected, const char* name) {
            uint32_t v = 0xFFFFFFFFU;
            EXPECT_TRUE(ap->read32(addr, v)) << "Read failed for " << name;
            EXPECT_EQ(v, expected) << "Reset mismatch for " << name;
        };

        check_rst(AIA_APLIC_M_BASE + regs::aia::DOMAINCFG_OFFSET, regs::aia::DOMAINCFG_RESET,
                  "APLIC.DOMAINCFG");
        check_rst(PMU_BASE + regs::pmu::PWR_CTRL_OFFSET, regs::pmu::PWR_CTRL_RESET, "PMU.PWR_CTRL");
        check_rst(PMU_BASE + regs::pmu::PLL_STAT_OFFSET, regs::pmu::PLL_STAT_RESET, "PMU.PLL_STAT");
        check_rst(MAILBOX_BASE + regs::mailbox::VERSION_ID_OFFSET, regs::mailbox::VERSION_ID_RESET,
                  "MAILBOX.VERSION_ID");
        check_rst(SPINLOCK_BASE + regs::spinlock::SYSSTATUS_OFFSET, (32U << 16) | 1U,
                  "SPINLOCK.SYSSTATUS");
        check_rst(SYSTEM_DMA_BASE + regs::dma::GLOBAL_CTRL_OFFSET, regs::dma::GLOBAL_CTRL_RESET,
                  "DMA.GLOBAL_CTRL");
        check_rst(CIPHERS_BASE + regs::ciphers::STAT_OFFSET, regs::ciphers::STAT_RESET,
                  "CIPHERS.STAT");
        check_rst(UFS_BASE + regs::ufs_qspi::UFS_CAP_OFFSET, regs::ufs_qspi::UFS_CAP_RESET,
                  "UFS.CAP");
        check_rst(QSPI_BASE + regs::ufs_qspi::QSPI_SCKDIV_OFFSET, regs::ufs_qspi::QSPI_SCKDIV_RESET,
                  "QSPI.SCKDIV");
        check_rst(GMAC0_BASE + regs::tsn_gmac::MAC_VERSION_OFFSET,
                  regs::tsn_gmac::MAC_VERSION_RESET, "GMAC0.VERSION");
        check_rst(DPU0_BASE + regs::dpu::WIDTH_OFFSET, regs::dpu::WIDTH_RESET, "DPU0.WIDTH");
        check_rst(GPU_BASE + regs::phy_and_mm_stubs::GPU_ID_OFFSET,
                  regs::phy_and_mm_stubs::GPU_ID_RESET, "GPU.ID");
        check_rst(IOMMU_BASE + regs::iommu::CAPABILITIES_LO_OFFSET,
                  regs::iommu::CAPABILITIES_LO_RESET, "IOMMU.CAP_LO");
        check_rst(PHY_STUBS_BASE + regs::phy_and_mm_stubs::DDR_PHY_STAT_OFFSET,
                  regs::phy_and_mm_stubs::DDR_PHY_STAT_RESET, "PHY.DDR_STAT");
        check_rst(UCIE_APERTURE_BASE + regs::ucie::LINK_STAT_OFFSET, regs::ucie::LINK_STAT_RESET,
                  "UCIE.LINK_STAT");

        // Unmapped region must return TLM error (not silent OK)
        uint32_t dummy = 0;
        EXPECT_FALSE(ap->read32(0x7FFF0000ULL, dummy));
        EXPECT_FALSE(ap->write32(0x7FFF0000ULL, 0x1234U));

        // Read-only Boot ROM must ignore writes and preserve original contents
        uint32_t rom_before = 0;
        uint32_t rom_after = 0;
        EXPECT_TRUE(ap->read32(BOOT_ROM_BASE, rom_before));
        ap->write32(BOOT_ROM_BASE, 0xDEADBEEFU);
        EXPECT_TRUE(ap->read32(BOOT_ROM_BASE, rom_after));
        EXPECT_EQ(rom_after, rom_before);
    });
}

K3X_SC_GTEST_MAIN()
