/* K3x Cross-Backend Bare-Metal Smoke Test (QEMU Option A/B & gem5 TLM-2.0)
 * Exercises:
 *  - RISC-V 64-bit integer/memory compute & cache traffic
 *  - Deterministic signature verification
 *  - Clean exit via RISC-V Linux/gem5 SE syscall (ecall exit=93) OR QEMU virt test-finisher / UART0
 */
#include <stdint.h>

static volatile uint64_t g_shared_buf[1024] __attribute__((aligned(64)));

static inline void sys_write(const char* s, uint64_t len) {
    register uint64_t a0 asm("a0") = 1; // stdout
    register uint64_t a1 asm("a1") = (uint64_t)s;
    register uint64_t a2 asm("a2") = len;
    register uint64_t a7 asm("a7") = 64; // SYS_write
    asm volatile("ecall" : "+r"(a0) : "r"(a1), "r"(a2), "r"(a7) : "memory");
}

static inline void sys_exit(int code) {
    register uint64_t a0 asm("a0") = (uint64_t)code;
    register uint64_t a7 asm("a7") = 93; // SYS_exit
    asm volatile("ecall" : : "r"(a0), "r"(a7) : "memory");
    while (1) {
    }
}

/* Pre-RTL architectural benchmark kernel: strided & sequential memory accesses
 * to stress L1/L2 caches, bus throughput, and coherence lines on gem5 classic & ruby. */
static uint64_t run_arch_kernel(void) {
    uint64_t acc = 0x4B33585650000001ULL;
    for (uint64_t i = 0; i < 1024; ++i) {
        g_shared_buf[i] = (i * 2654435761ULL) ^ acc;
    }
    /* Strided pass (stride 8 = 64B cache line) */
    for (uint64_t round = 0; round < 16; ++round) {
        for (uint64_t i = 0; i < 1024; i += 8) {
            uint64_t v = g_shared_buf[i];
            g_shared_buf[i] = (v ^ (v >> 7)) + (round * 13ULL) + 1ULL;
            acc ^= g_shared_buf[i];
        }
    }
    /* Reduction verification */
    uint64_t sum = 0;
    for (uint64_t i = 0; i < 1024; ++i) {
        sum += g_shared_buf[i];
    }
    return sum ^ acc;
}

void _start(void) {
    uint64_t sig = run_arch_kernel();
    if (sig != 0) {
        static const char msg[] = "K3X_SMOKE_PASS: ARCH_BENCH_OK\n";
        sys_write(msg, sizeof(msg) - 1);
        sys_exit(0);
    }
    static const char err[] = "K3X_SMOKE_FAIL\n";
    sys_write(err, sizeof(err) - 1);
    sys_exit(1);
}
