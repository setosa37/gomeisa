#include "arch/i386/trap.h"
#include "gomeisa/types.h"

/* from arch/i386/trap.h
 * struct trap_frame
 */

#define VEC_NO_EXCEPTION_MASK (~0x1F)

/* Exception Code */
#define FAULT_DIVIDE_ERROR 0
#define FAULT_OR_TRAP_DEBUG 1
#define NMI_INTERRUPT 2
#define TRAP_BREAKPOINT 3
#define TRAP_OVERFLOW 4
#define FAULT_BOUND_RANGE_EXCEEDED 5
#define FAULT_INVALID_OPCODE 6
#define FAULT_DEVICE_NOT_AVAILABLE 7
#define ABORT_DOUBLE_FAULT 8
/* 9 is reserved ;P */
#define FAULT_INVALID_TSS 10
#define FAULT_SEGMENT_NOT_PRESENT 11
#define FAULT_STACK_SEGMENT_FAULT 12
#define FAULT_GENERAL_PROTECTION 13
#define FAULT_PAGE_FAULT 14
/* 15 is reserved ;P */
#define FAULT_FPU_ERROR 16
#define FAULT_ALIGNMENT_CHECK 17
#define ABORT_MACHINE_CHECK 18
#define FAULT_SIMD_FLOATING_POINT 19
/* 21-31 is reserved ;P */

/* Interrupt Code */
#define IRQ_TIMER 32
#define IRQ_KEYBOARD 33

/* Called by arch/i386/trap.h, with register dump */
void trap_handler(struct trap_frame *tf)
{
  uint32_t is_irq = (tf->vec_no & VEC_NO_EXCEPTION_MASK) != 0;
  if (is_irq)
  {
    if (tf->vec_no < 48) /* Hardware Interrupt */
    {
      /* TODO: Do Something */
    }
    else /* Software Interrupt */
    {
      /* TODO: Do Something */
    }
  }
  else
  {
    switch (tf->vec_no)
    {
      case TRAP_BREAKPOINT:
        break;
      case FAULT_PAGE_FAULT:
        /* STUB! TODO: Fix Page Table */
        break;
      case TRAP_OVERFLOW:
      case FAULT_DIVIDE_ERROR:
      case FAULT_BOUND_RANGE_EXCEEDED:
      case FAULT_INVALID_OPCODE:
      case FAULT_DEVICE_NOT_AVAILABLE:
      case FAULT_INVALID_TSS:
      case FAULT_SEGMENT_NOT_PRESENT:
      case FAULT_STACK_SEGMENT_FAULT:
      case FAULT_GENERAL_PROTECTION:
      case FAULT_FPU_ERROR:
      case FAULT_ALIGNMENT_CHECK:
      case FAULT_SIMD_FLOATING_POINT:
        /* STUB: Just Die */
        /* TODO:
         * Kill and Send Signal to User Process
         * Or Panic if from Kernel
         */
      case FAULT_OR_TRAP_DEBUG:
        /* STUB: Then Perish. */
      case ABORT_DOUBLE_FAULT:
      case ABORT_MACHINE_CHECK:
      case NMI_INTERRUPT:
      default:
        /* TODO: Panic here */
        while (1) { __asm__ volatile("cli; hlt"); }
    }
  }
}
