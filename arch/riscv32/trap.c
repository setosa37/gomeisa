#include "arch/riscv32/trap.h"
#include "gomeisa/types.h"

/* from arch/riscv32/trap.h
 * struct trap_frame
 */

#define SCAUSE_INTERRUPT_MASK (1U << 31)
#define SCAUSE_CODE_MASK (~SCAUSE_INTERRUPT_MASK)

/* S-mode Exception Code */
#define EXC_ECALL_FROM_U 8
#define EXC_ECALL_FROM_S 9

/* S-mode Interrupt Code */
#define IRQ_S_SOFT 1
#define IRQ_S_TIMER 5
#define IRQ_S_EXT 9

/* Called by arch/riscv32/trap.S, with register dump */
void trap_handler(struct trap_frame *tf)
{
    uint32_t is_irq = (tf->scause & SCAUSE_INTERRUPT_MASK) != 0;
    uint32_t code = tf->scause & SCAUSE_CODE_MASK;

    if (is_irq)
    {
        switch (code)
        {
        case IRQ_S_TIMER:
            /* TODO: Timer tick interrupt */
            break;
        case IRQ_S_EXT:
            /* TODO: PLIC external interrupt */
            break;
        default:
            while (1) { __asm__ volatile("wfi"); }
        }
    }
    else
    {
        switch (code)
        {
        case EXC_ECALL_FROM_S:
        case EXC_ECALL_FROM_U:
            tf->sepc += 4;
            /* STUB: for test ecall jump */
            while (1) { __asm__ volatile("wfi"); }
            break;
        default:
            /* TODO: Panic here */
            while (1) { __asm__ volatile("wfi"); }
        }
    }
}
