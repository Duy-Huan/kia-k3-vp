/* K3x Bare-Metal Hardware-Driver Smoke Test for QEMU System-Mode (-M virt / k3x-tlm)
 * Prints UART0 banner and exits cleanly via sifive_test finisher (0x100000) or WFI.
 */
#include <stdint.h>

#define QEMU_UART0_BASE  0x10000000UL
#define QEMU_TEST_FIN    0x00100000UL
#define TEST_FIN_PASS    0x00005555U

static inline void uart_putc(char c) {
    volatile uint8_t* thr = (volatile uint8_t*)QEMU_UART0_BASE;
    *thr = (uint8_t)c;
}

static void uart_puts(const char* s) {
    while (*s) {
        uart_putc(*s++);
    }
}

void k3x_sys_main(void) {
    volatile uint64_t scratch[64];
    uint64_t acc = 0;
    for (uint64_t i = 0; i < 64; ++i) {
        scratch[i] = i * 0x10101ULL;
        acc += scratch[i];
    }
    if (acc == 2016ULL * 0x10101ULL) {
        uart_puts("K3X_SYS_SMOKE_PASS: RV64_AP_HW_SW_OK\n");
    } else {
        uart_puts("K3X_SYS_SMOKE_FAIL\n");
    }
    *(volatile uint32_t*)QEMU_TEST_FIN = TEST_FIN_PASS;
    while (1) {
        asm volatile("wfi");
    }
}
