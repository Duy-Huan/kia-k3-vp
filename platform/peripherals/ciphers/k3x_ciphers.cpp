#include "k3x_ciphers.h"
#include <algorithm>
#include <cstring>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <vector>

namespace k3x {

using namespace k3x::regs::ciphers;

k3x_ciphers::k3x_ciphers(const sc_core::sc_module_name& nm)
    : vcml::peripheral(nm), in("in"), dma_out("dma_out"), irq("irq"), m_ctrl(0), m_stat(STAT_RESET),
      m_irq_stat(0), m_src_lo(0), m_src_hi(0), m_dst_lo(0), m_dst_hi(0), m_data_len(0) {
    m_key.fill(0);
    m_iv.fill(0);
    m_digest.fill(0);
    m_efuse.fill(0);
}

void k3x_ciphers::reset() {
    vcml::peripheral::reset();
    m_ctrl = 0;
    m_stat = STAT_RESET;
    m_irq_stat = 0;
    m_src_lo = 0;
    m_src_hi = 0;
    m_dst_lo = 0;
    m_dst_hi = 0;
    m_data_len = 0;
    m_key.fill(0);
    m_iv.fill(0);
    m_digest.fill(0);
    update_irq();
}

void k3x_ciphers::update_irq() {
    if (irq.is_bound()) {
        irq.write((m_irq_stat & 0x1U) != 0);
    }
}

void k3x_ciphers::run_crypto() {
    uint32_t algo = (m_ctrl >> 1) & 0x7U;
    bool decrypt = (m_ctrl & 0x10U) != 0;
    bool irq_en = (m_ctrl & 0x20U) != 0;

    uint64_t src = (static_cast<uint64_t>(m_src_hi) << 32) | m_src_lo;
    uint64_t dst = (static_cast<uint64_t>(m_dst_hi) << 32) | m_dst_lo;

    std::vector<uint8_t> in_buf(m_data_len, 0);
    if (m_data_len > 0 && dma_out.read(src, in_buf.data(), m_data_len) != tlm::TLM_OK_RESPONSE) {
        m_stat = 0x5U; // IDLE | ERR
        return;
    }

    if (algo == 2U || algo == 3U) {
        const EVP_MD* md = (algo == 2U) ? EVP_sha256() : EVP_sm3();
        uint8_t out_md[32] = {};
        unsigned int out_len = 0;
        EVP_Digest(in_buf.data(), in_buf.size(), out_md, &out_len, md, nullptr);
        for (size_t i = 0; i < 8; ++i) {
            m_digest[i] = (static_cast<uint32_t>(out_md[i * 4 + 0]) << 24) |
                          (static_cast<uint32_t>(out_md[i * 4 + 1]) << 16) |
                          (static_cast<uint32_t>(out_md[i * 4 + 2]) << 8) |
                          (static_cast<uint32_t>(out_md[i * 4 + 3]));
        }
        m_stat = 0x3U; // IDLE | DONE
    } else {
        if (m_data_len == 0 || (m_data_len % 16U) != 0) {
            m_stat = 0x5U; // IDLE | ERR
            return;
        }
        const EVP_CIPHER* cipher = (algo == 0U) ? EVP_aes_128_cbc() : EVP_aes_128_ctr();
        uint8_t key_bytes[16];
        uint8_t iv_bytes[16];
        std::memcpy(key_bytes, m_key.data(), 16);
        std::memcpy(iv_bytes, m_iv.data(), 16);

        std::vector<uint8_t> out_buf(m_data_len + 16, 0);
        EVP_CIPHER_CTX* ctx = EVP_CIPHER_CTX_new();
        EVP_CipherInit_ex(ctx, cipher, nullptr, key_bytes, iv_bytes, decrypt ? 0 : 1);
        EVP_CIPHER_CTX_set_padding(ctx, 0);
        int out_l1 = 0;
        int out_l2 = 0;
        EVP_CipherUpdate(ctx, out_buf.data(), &out_l1, in_buf.data(), static_cast<int>(m_data_len));
        EVP_CipherFinal_ex(ctx, out_buf.data() + out_l1, &out_l2);
        EVP_CIPHER_CTX_free(ctx);

        if (dma_out.write(dst, out_buf.data(), m_data_len) != tlm::TLM_OK_RESPONSE) {
            m_stat = 0x5U;
            return;
        }
        m_stat = 0x3U; // IDLE | DONE
    }

    if (irq_en) {
        m_irq_stat |= 0x1U;
        update_irq();
    }
}

tlm::tlm_response_status k3x_ciphers::read(const vcml::range& addr, void* data,
                                           const vcml::tlm_sbi& info) {
    uint64_t off = addr.start;
    uint32_t val = 0;

    if (off == CTRL_OFFSET)
        val = m_ctrl;
    else if (off == STAT_OFFSET)
        val = m_stat;
    else if (off == IRQ_STAT_OFFSET)
        val = m_irq_stat;
    else if (off == SRC_LO_OFFSET)
        val = m_src_lo;
    else if (off == SRC_HI_OFFSET)
        val = m_src_hi;
    else if (off == DST_LO_OFFSET)
        val = m_dst_lo;
    else if (off == DST_HI_OFFSET)
        val = m_dst_hi;
    else if (off == DATA_LEN_OFFSET)
        val = m_data_len;
    else if (off >= KEY_0_3_OFFSET && off < KEY_0_3_OFFSET + 16U)
        val = m_key[(off - KEY_0_3_OFFSET) / 4U];
    else if (off >= IV_0_3_OFFSET && off < IV_0_3_OFFSET + 16U)
        val = m_iv[(off - IV_0_3_OFFSET) / 4U];
    else if (off >= DIGEST_0_7_OFFSET && off < DIGEST_0_7_OFFSET + 32U)
        val = m_digest[(off - DIGEST_0_7_OFFSET) / 4U];
    else if (off == TRNG_DATA_OFFSET)
        RAND_bytes(reinterpret_cast<unsigned char*>(&val), sizeof(val));
    else if (off >= EFUSE_0_7_OFFSET && off < EFUSE_0_7_OFFSET + 32U)
        val = m_efuse[(off - EFUSE_0_7_OFFSET) / 4U];

    std::memcpy(data, &val, std::min<size_t>(sizeof(val), addr.length()));
    return tlm::TLM_OK_RESPONSE;
}

tlm::tlm_response_status k3x_ciphers::write(const vcml::range& addr, const void* data,
                                            const vcml::tlm_sbi& info) {
    uint64_t off = addr.start;
    uint32_t val = 0;
    std::memcpy(&val, data, std::min<size_t>(sizeof(val), addr.length()));

    if (off == CTRL_OFFSET) {
        m_ctrl = val;
        if ((val & 0x1U) != 0) {
            run_crypto();
        }
    } else if (off == IRQ_STAT_OFFSET) {
        m_irq_stat &= ~val;
        update_irq();
    } else if (off == SRC_LO_OFFSET)
        m_src_lo = val;
    else if (off == SRC_HI_OFFSET)
        m_src_hi = val;
    else if (off == DST_LO_OFFSET)
        m_dst_lo = val;
    else if (off == DST_HI_OFFSET)
        m_dst_hi = val;
    else if (off == DATA_LEN_OFFSET)
        m_data_len = val;
    else if (off >= KEY_0_3_OFFSET && off < KEY_0_3_OFFSET + 16U)
        m_key[(off - KEY_0_3_OFFSET) / 4U] = val;
    else if (off >= IV_0_3_OFFSET && off < IV_0_3_OFFSET + 16U)
        m_iv[(off - IV_0_3_OFFSET) / 4U] = val;
    else if (off >= EFUSE_0_7_OFFSET && off < EFUSE_0_7_OFFSET + 32U) {
        m_efuse[(off - EFUSE_0_7_OFFSET) / 4U] |= val; // OTP OR-fuse semantics
    }

    return tlm::TLM_OK_RESPONSE;
}

} // namespace k3x
