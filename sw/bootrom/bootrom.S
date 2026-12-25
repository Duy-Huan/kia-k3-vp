/* K3x 128KB BootROM Reset Vector Stub (RISC-V64)
 * Jumps to LPDDR entry (0x8000_0000) or halts cleanly in WFI loop.
 */
.section .text.boot
.global _start
_start:
    li t0, 0x80000000
    jr t0
1:
    wfi
    j 1b
