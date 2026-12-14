#ifndef _KERNEL_IO_H
#define _KERNEL_IO_H

#include "asm/io.h" /* arch/ * /include/asm/io.h */
#include "gomeisa/types.h"

/* from gomeisa/types.h:
 * vaddr_t
 */

/* from asm/io.h:
 * ARCH_HAS_PIO
 */

#define PIO_RESERVED_BASE 0x00010000UL
#define PIO_RESERVED_SIZE 0x00010000UL
#define PIO_RESERVED_END (PIO_RESERVED_BASE + PIO_RESERVED_SIZE)

static inline vaddr_t ioportmap(uint16_t port)
{
  return (vaddr_t)(PIO_RESERVED_BASE + port);
}

static inline uint8_t ioread8(vaddr_t addr)
{
  #if ARCH_HAS_PIO
  if (addr >= PIO_RESERVED_BASE && addr < PIO_RESERVED_END)
  {
    return inb((uint16_t)(addr - PIO_PRESERVED_BASE));
  }
  #endif
  return _readb(addr);
}

static inline void iowrite8(vaddr_t addr, uint8_t val)
{
  #if ARCH_HAS_PIO
  if (addr >= PIO_RESERVED_BASE && addr < PIO_RESERVED_END)
  {
    outb((uint16_t)(addr - PIO_PRESERVED_BASE), val);
    return;
  }
  #endif
  _writeb(addr, val);
  return;
}

#endif /* _KERNEL_IO_H */
