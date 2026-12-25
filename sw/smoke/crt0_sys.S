.section .text.init
.global _start
_start:
    csrr t0, mhartid
    bnez t0, 1f
    la sp, _stack_top
    call k3x_sys_main
1:
    wfi
    j 1b
