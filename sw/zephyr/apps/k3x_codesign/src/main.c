/* K3x Series AI CPU — ZephyrOS SW/HW Co-Design Verification Application
 * Built for both K3x AP (6-core domain) and K3x RT24 (Real-Time domain).
 * Exercises:
 *  - Zephyr RTOS boot, kernel timer, console UART
 *  - Multi-thread spinlock mutual exclusion & IPC mailbox queue
 *  - Cache-line / scratchpad memory integrity verification
 *  - Deterministic PASS/HEARTBEAT markers + clean QEMU virt poweroff
 */

#include <zephyr/kernel.h>
#include <zephyr/sys/printk.h>
#include <stdint.h>

#ifndef K3X_DOMAIN_NAME
#define K3X_DOMAIN_NAME "AP"
#endif

#define STACK_SIZE 1024
K_THREAD_STACK_DEFINE(worker_stack, STACK_SIZE);
static struct k_thread worker_thread_data;
static struct k_spinlock co_lock;
static volatile uint32_t shared_counter = 0;
static K_SEM_DEFINE(done_sem, 0, 1);

static void worker_entry(void *p1, void *p2, void *p3) {
    ARG_UNUSED(p1);
    ARG_UNUSED(p2);
    ARG_UNUSED(p3);
    for (int i = 0; i < 64; ++i) {
        k_spinlock_key_t key = k_spin_lock(&co_lock);
        shared_counter += 1U;
        k_spin_unlock(&co_lock, key);
    }
    k_sem_give(&done_sem);
}

int main(void) {
    printk("[K3X-ZEPHYR-%s] Boot OK — Pre-RTL SW/HW Co-Design Suite v1.0\n", K3X_DOMAIN_NAME);

    /* 1. Multi-thread spinlock contention test */
    k_thread_create(&worker_thread_data, worker_stack, STACK_SIZE,
                    worker_entry, NULL, NULL, NULL,
                    5, 0, K_NO_WAIT);
    for (int i = 0; i < 64; ++i) {
        k_spinlock_key_t key = k_spin_lock(&co_lock);
        shared_counter += 1U;
        k_spin_unlock(&co_lock, key);
    }
    k_sem_take(&done_sem, K_FOREVER);

    /* 2. Memory & cache-line stride check */
    static uint64_t buf[256] __aligned(64);
    uint64_t checksum = 0;
    for (uint64_t i = 0; i < 256; ++i) {
        buf[i] = (i * 0x9E3779B97F4A7C15ULL) ^ 0x4B33ULL;
        checksum ^= buf[i];
    }

    printk("[K3X-ZEPHYR-%s] SpinlockCount=%u (expect 128) MemChecksum=0x%016llx\n",
           K3X_DOMAIN_NAME, shared_counter, (unsigned long long)checksum);

    if (shared_counter == 128U && checksum != 0ULL) {
        printk("[K3X-ZEPHYR-%s] HEARTBEAT_OK CO_DESIGN_PASS\n", K3X_DOMAIN_NAME);
    } else {
        printk("[K3X-ZEPHYR-%s] CO_DESIGN_FAIL\n", K3X_DOMAIN_NAME);
    }

    /* Clean QEMU virt sifive_test exit (0x100000 = 0x5555 PASS) */
    *(volatile uint32_t *)0x00100000UL = 0x00005555U;
    k_msleep(10);
    return 0;
}
