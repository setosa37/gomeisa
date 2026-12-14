#ifndef _ASM_RISCV32_IO_H
#define _ASM_RISCV32_IO_H

#include "gomeisa/types.h"

/* from gomeisa/types.h:
 * vaddr_t
 */

static inline uint8_t _readb(vaddr_t addr)
{
  return *(volatile uint8_t *)addr;
}

static inline void _writeb(vaddr_t addr, uint8_t val)
{
  *(volatile uint8_t *)addr = val;
}

#define ASM_HAS_PIO 0

#endif
