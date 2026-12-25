#include "k3x_test_harness.h"
#include "k3x_registers.h"
#include "peripherals/ciphers/k3x_ciphers.h"
#include <cstring>

using namespace k3x;
using namespace k3x::regs::ciphers;

TEST(K3xCiphersUnit, AesSm4Sha256Sm3TrngAndEfuse) {
    k3x::test::peripheral_harness tb("tb");
    k3x_ciphers dut("ciphers");
    vcml::generic::bus bus("bus");
    vcml::generic::memory ram("ram", 64 * vcml::KiB);

    tb.clk_src.clk.bind(dut.clk);
    tb.clk_src.clk.bind(bus.clk);
    tb.clk_src.clk.bind(ram.clk);
    tb.rst_src.rst.bind(dut.rst);
    tb.rst_src.rst.bind(bus.rst);
    tb.rst_src.rst.bind(ram.rst);

    bus.bind(tb.out);
    bus.bind(dut.dma_out);
    bus.bind(dut.in, 0x00000000, 0x00000FFF);
    bus.bind(ram.in, 0x00010000, 0x0001FFFF);
    dut.irq.bind(tb.irq_in[0]);

    k3x::test::run_in_sc_thread([&]() {
        // 1. TRNG returns entropy
        uint32_t r1 = tb.rd(TRNG_DATA_OFFSET);
        uint32_t r2 = tb.rd(TRNG_DATA_OFFSET);
        EXPECT_NE(r1, r2);

        // 2. OTP Efuse write-once OR semantics (bits only transition 0 -> 1)
        tb.wr(EFUSE_0_7_OFFSET, 0x0F0F0F0FU);
        EXPECT_EQ(tb.rd(EFUSE_0_7_OFFSET), 0x0F0F0F0FU);
        tb.wr(EFUSE_0_7_OFFSET, 0xF0000000U);
        EXPECT_EQ(tb.rd(EFUSE_0_7_OFFSET), 0xFF0F0F0FU);

        // 3. SHA-256 of "abc" = ba7816bf 8f01cfea 414140de 5dae2223 b00361a3 96177a9c b410ff61
        // f20015ad
        const char msg[] = "abc";
        ASSERT_EQ(tb.out.write(0x00010000, msg, 3), tlm::TLM_OK_RESPONSE);
        tb.wr(SRC_LO_OFFSET, 0x00010000U);
        tb.wr(SRC_HI_OFFSET, 0U);
        tb.wr(DATA_LEN_OFFSET, 3U);
        tb.wr(CTRL_OFFSET, (2U << 1) | 0x21U); // ALGO=2 (SHA256) | IRQ_EN | START
        EXPECT_TRUE(tb.irq_in[0].read());
        EXPECT_EQ(tb.rd(DIGEST_0_7_OFFSET), 0xBA7816BFU);
        EXPECT_EQ(tb.rd(DIGEST_0_7_OFFSET + 28U), 0xF20015ADU);
        tb.wr(IRQ_STAT_OFFSET, 1U);
        EXPECT_FALSE(tb.irq_in[0].read());

        // 4. SM3 of "abc" = 66c7f0f4 62eeedd9 d1f2d46b dc10e4e2 4167c487 5cf2f7a2 297da02b 8f4ba8e0
        tb.wr(CTRL_OFFSET, (3U << 1) | 0x01U); // ALGO=3 (SM3) | START
        EXPECT_EQ(tb.rd(DIGEST_0_7_OFFSET), 0x66C7F0F4U);
        EXPECT_EQ(tb.rd(DIGEST_0_7_OFFSET + 28U), 0x8F4BA8E0U);

        // 5. AES-128-CBC encrypt & decrypt round-trip
        const uint8_t pt[16] = {'K', '3', 'X', '_', 'V', 'P', '_', 'C',
                                'I', 'P', 'H', 'E', 'R', '1', '2', '3'};
        ASSERT_EQ(tb.out.write(0x00010100, pt, 16), tlm::TLM_OK_RESPONSE);
        for (uint32_t i = 0; i < 4; ++i) {
            tb.wr(KEY_0_3_OFFSET + i * 4U, 0x01020304U + i);
            tb.wr(IV_0_3_OFFSET + i * 4U, 0xA0B0C0D0U + i);
        }
        tb.wr(SRC_LO_OFFSET, 0x00010100U);
        tb.wr(DST_LO_OFFSET, 0x00010200U);
        tb.wr(DST_HI_OFFSET, 0U);
        tb.wr(DATA_LEN_OFFSET, 16U);
        tb.wr(CTRL_OFFSET, (0U << 1) | 0x01U); // AES128-CBC Encrypt
        EXPECT_EQ(tb.rd(STAT_OFFSET) & 0x2U, 0x2U);
        EXPECT_EQ(tb.rd(CTRL_OFFSET), 0x01U);
        EXPECT_EQ(tb.rd(IRQ_STAT_OFFSET), 0x00U);
        EXPECT_EQ(tb.rd(SRC_LO_OFFSET), 0x00010100U);
        EXPECT_EQ(tb.rd(SRC_HI_OFFSET), 0U);
        EXPECT_EQ(tb.rd(DST_LO_OFFSET), 0x00010200U);
        EXPECT_EQ(tb.rd(DST_HI_OFFSET), 0U);
        EXPECT_EQ(tb.rd(DATA_LEN_OFFSET), 16U);
        EXPECT_EQ(tb.rd(KEY_0_3_OFFSET), 0x01020304U);
        EXPECT_EQ(tb.rd(IV_0_3_OFFSET), 0xA0B0C0D0U);

        uint8_t ct[16] = {};
        ASSERT_EQ(tb.out.read(0x00010200, ct, 16), tlm::TLM_OK_RESPONSE);
        EXPECT_NE(std::memcmp(pt, ct, 16), 0);

        // Decrypt back
        tb.wr(SRC_LO_OFFSET, 0x00010200U);
        tb.wr(DST_LO_OFFSET, 0x00010300U);
        tb.wr(CTRL_OFFSET, (0U << 1) | 0x11U); // AES128-CBC Decrypt
        uint8_t rt[16] = {};
        ASSERT_EQ(tb.out.read(0x00010300, rt, 16), tlm::TLM_OK_RESPONSE);
        EXPECT_EQ(std::memcmp(pt, rt, 16), 0);

        // 6. SM4-CBC encrypt & decrypt round-trip
        tb.wr(SRC_LO_OFFSET, 0x00010100U);
        tb.wr(DST_LO_OFFSET, 0x00010400U);
        tb.wr(CTRL_OFFSET, (1U << 1) | 0x01U); // SM4-CBC Encrypt
        tb.wr(SRC_LO_OFFSET, 0x00010400U);
        tb.wr(DST_LO_OFFSET, 0x00010500U);
        tb.wr(CTRL_OFFSET, (1U << 1) | 0x11U); // SM4-CBC Decrypt
        ASSERT_EQ(tb.out.read(0x00010500, rt, 16), tlm::TLM_OK_RESPONSE);
        EXPECT_EQ(std::memcmp(pt, rt, 16), 0);

        // 7. Error cases: invalid length, unmapped SRC, unmapped DST
        tb.wr(DATA_LEN_OFFSET, 7U); // not multiple of 16
        tb.wr(CTRL_OFFSET, (0U << 1) | 0x01U);
        EXPECT_EQ(tb.rd(STAT_OFFSET) & 0x4U, 0x4U); // ERR

        tb.wr(SRC_LO_OFFSET, 0x00010100U);
        tb.wr(DST_LO_OFFSET, 0xF0000000U);
        tb.wr(DATA_LEN_OFFSET, 16U);
        tb.wr(CTRL_OFFSET, (0U << 1) | 0x01U);
        EXPECT_EQ(tb.rd(STAT_OFFSET) & 0x4U, 0x4U); // ERR on DST DMA write

        tb.wr(SRC_LO_OFFSET, 0xF0000000U);
        tb.wr(DATA_LEN_OFFSET, 16U);
        tb.wr(CTRL_OFFSET, (2U << 1) | 0x01U);
        EXPECT_EQ(tb.rd(STAT_OFFSET) & 0x4U, 0x4U); // ERR on SRC DMA read

        tb.pulse_reset();
        EXPECT_EQ(tb.rd(STAT_OFFSET), STAT_RESET);
    });
}

K3X_SC_GTEST_MAIN()
