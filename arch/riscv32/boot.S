#include "generated/kconfig.h"

/* from arch/riscv32/linker.lds:
 * __bss_start
 * __bss_end
 * __stack_top
 */

/* from generated/kconfig.h:
 * CONFIG_RV_M_MODE
 * CONFIG_RV_BOOT_HARTID
 */

.section .text.boot
.global _start

/* assumed context:
 * a0 : hartid
 * a1 : DTB address
 * MMU is off (satp = 0)
 */

.extern setup /* defined in arch/riscv32/setup.c */

/* CPU can enter here in M Mode or S Mode.
 * Specified as CONFIG_RV_M_MODE macro.
 */

_start:
#ifdef CONFIG_RV_M_MODE
        /* a0=hartid is not ensured in Bare metal booting. */
        csrr a0, mhartid
        /* TODO: support M-mode dtb linking */
        j .Lm_trap_halt
#endif
        li t0, CONFIG_RV_BOOT_HARTID
        bne a0, t0, .Lsecondary_halt

#ifdef CONFIG_RV_M_MODE
        /* prevent interrupt while booting */
        csrw mie, zero
        csrw mip, zero
#endif

        la sp, __stack_top
        
        la t0, __bss_start
        la t1, __bss_end

.Lbss_init:
        bgeu t0, t1, .Lbss_init_done
        sw zero, 0(t0)
        addi t0, t0, 4
        j .Lbss_init
        
.Lbss_init_done:
        /* End State: 
         * Core is in S-Mode
         * PMP is set
         * M-Mode Interrupts/Exceptions are delegated to S-Mode
         * 
         * All is satisfied if already in S-Mode
         */
#ifdef CONFIG_RV_M_MODE
        /* For unexpected M-Mode Exception */
        la t0, .Lm_trap_halt
        csrw mtvec, t0

        /* Delegate M-Mode Interrupts/Exceptions */
        li t0, 0xffff
        csrw medeleg, t0
        csrw mideleg, t0

        /* PMP set */
        li t0, 0xffffffff
        csrw pmpaddr0, t0
        li t0, 0x1f
        csrw pmpcfg0, t0

        /* mstatus.MPP = 01, MIE = 0, MPIE = 0 */
        csrr t0, mstatus
        li t1, ~((3 << 11) | (1 << 7) | (1 << 3))
        and t0, t0, t1
        li t1, (1 << 11)
        or t0, t0, t1
        csrw mstatus, t0

        /* mret to setup as S-Mode */
        la t0, setup
        csrw mepc, t0
        mret
#else /* CONFIG_RV_M_MODE */  
        call setup /* defined in arch/riscv32/setup.c */
#endif /* CONFIG_RV_M_MODE */

.align 2
.Lm_trap_halt:
        wfi
        j .Lm_trap_halt
.Lsecondary_halt:
        wfi
        j .Lsecondary_halt
